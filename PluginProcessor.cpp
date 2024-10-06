#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "MovementIn.h"
#include "SensorToAudio.cpp"

//==============================================================================
EnvironmentalInstrumentsAudioProcessor::EnvironmentalInstrumentsAudioProcessor()
    : AudioProcessor (
        BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
        movementIn(std::make_unique<MovementIn>(*this)),
        sensorToAudio(std::make_unique<SensorToAudio>(*movementIn)),
        inputAvailableLock(0), outputAvailableLock(1)
{
    // Set up the bus layout for standalone and plugin modes
    BusesLayout layout;
    if (wrapperType == AudioProcessor::WrapperType::wrapperType_Standalone)
    {
        // Stereo for the standalone
        layout.outputBuses.add(juce::AudioChannelSet::stereo());
    }
    else
    {
        // Otherwise, mono output for plugin versions
        layout.outputBuses.add(juce::AudioChannelSet::mono());
    }
    setBusesLayout(layout);

    logMessage("Version " + std::to_string(PROJECT_VERSION_MAJOR) + "." 
                          + std::to_string(PROJECT_VERSION_MINOR) + "." 
                          + std::to_string(PROJECT_VERSION_PATCH));
    // Show build info to make sure we actually built
    logMessage("Build " __DATE__ " " __TIME__ " " CMAKE_BUILD_TYPE);

    // tell OpenMP (libtorch) threads to not spin CPU when doing nothing
    setenv("OMP_WAIT_POLICY", "PASSIVE", 1);
    backend = std::make_unique<Backend>();
    logMessage("backend initialized...");

    movementIn->startPolling();
}

EnvironmentalInstrumentsAudioProcessor::~EnvironmentalInstrumentsAudioProcessor()
{
    movementIn->stopPolling();
}

//==============================================================================
const juce::String EnvironmentalInstrumentsAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool EnvironmentalInstrumentsAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool EnvironmentalInstrumentsAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool EnvironmentalInstrumentsAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double EnvironmentalInstrumentsAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int EnvironmentalInstrumentsAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int EnvironmentalInstrumentsAudioProcessor::getCurrentProgram()
{
    return 0;
}

void EnvironmentalInstrumentsAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String EnvironmentalInstrumentsAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void EnvironmentalInstrumentsAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

bool EnvironmentalInstrumentsAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

//==============================================================================
void EnvironmentalInstrumentsAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // pre-playback initialisation
    audioBufferNumSamples = samplesPerBlock;

    // Load model
    juce::File modelFile = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                                .getParentDirectory()
                                .getParentDirectory()
                                .getChildFile("Resources/cornellbird_causal_epoch373_0.99.ts");

    if (modelFile.existsAsFile())
    {
        if (backend->load(modelFile.getFullPathName().toStdString()))
            logMessage("Model load error.");
        else
            logMessage("Model loaded.");
    }
    else
    {
        logMessage("Model file not found!");
    }
    if (!backend->is_loaded()) return;

    auto modelParams = backend->get_method_params("decode");
    // Get from model param: in_ratio
    sizeModelWindow = modelParams[1];

    modelOutputChannels = modelParams[2];

    backend->prepare(modelOutputChannels, "decode");

    int modelInputDim = modelParams[0];

    // Pre-allocate model audio buffers
    sensorAudio.setSize(modelInputDim, sizeModelWindow);
    modelAudio.setSize(modelOutputChannels, sizeModelWindow);
    // This will be transferred to audio out when model runs, so shouldn't contain garbage
    modelAudio.clear();

    // initialize model out buffer
    outModelBuffer = std::make_unique<circular_buffer<float>[]>(modelOutputChannels);
    for (int c(0); c < modelOutputChannels; c++)
        // TODO: make sure buffer is big enough to store model window and audio buffer plus some
        outModelBuffer[c].initialize(sizeModelWindow * 2);

    // Pre-allocate pointer vectors with number of channels
    inBuffersPts.reserve(modelInputDim);
    outBuffersPts.reserve(modelOutputChannels);
    inBuffersPts.clear();
    outBuffersPts.clear();

    // Fill with pointers to model buffers
    for (int c = 0; c < modelInputDim; ++c)
    {
        inBuffersPts.push_back(const_cast<float*>(sensorAudio.getReadPointer(c)));
    }
    for (int c = 0; c < modelOutputChannels; ++c)
    {
        outBuffersPts.push_back(modelAudio.getWritePointer(c));
    }

    // prepare to fill circular buffer with sensor data
    sensorToAudio->prepareToPlay(sampleRate, sizeModelWindow);
    runAudio = false;

    shouldStopBackend = false;
    backendThread = std::make_unique<std::thread>(
        &EnvironmentalInstrumentsAudioProcessor::runBackend, 
        this
    );
}

void EnvironmentalInstrumentsAudioProcessor::releaseResources()
{
    shouldStopBackend = true;
    if (backendThread && backendThread->joinable())
        {
            backendThread->join();
            backendThread.reset();
        }

    sensorToAudio->stopPolling();
}

// run backend loop
void EnvironmentalInstrumentsAudioProcessor::runBackend()
{
    while (!shouldStopBackend)
    {
        if (inputAvailableLock.try_acquire_for(std::chrono::milliseconds(200)))
        {
            backend->perform(inBuffersPts, outBuffersPts, sizeModelWindow, "decode", 1);
            outputAvailableLock.release();
        }
    }
}

void EnvironmentalInstrumentsAudioProcessor::processBlock (juce::AudioBuffer<float>& outBuffer,
                                              juce::MidiBuffer& midiMessages)
{
    if (!backend->is_loaded())
    {
        outBuffer.clear();
        return;
    }

    sensorToAudio->startPolling();

    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    // if not running audio, check if buffer is sufficient, 
    // shave to right size (throw away stale samples), start audio
    if (!runAudio && sensorToAudio->size() >= sizeModelWindow)
    {
        sensorToAudio->shave(sizeModelWindow);
        runAudio = true;
    }

    if (runAudio && sensorToAudio->size() >= sizeModelWindow && outputAvailableLock.try_acquire())
    // if (outputAvailableLock.try_acquire())
    {
        // fetch sensor data from SensorToAudio. This is the model input buffer
        sensorToAudio->readBuffer(sensorAudio, sizeModelWindow);

        // transfer from model out buffer to out circular buffer
        for (int c(0); c < modelOutputChannels; c++)
            outModelBuffer[c].put(modelAudio.getReadPointer(c), sizeModelWindow);

        // signal backend thread to process
        inputAvailableLock.release();
    }

    // transfer from out circular buffer to audio out buffer
    for (int c(0); c < outBuffer.getNumChannels(); c++)
    {
        // TODO: check if our output channel is greater than channels supplied by model output
        if (c >= modelOutputChannels)
            outBuffer.copyFrom(c, 0, outBuffer, c - 1, 0, audioBufferNumSamples);
        else
            outModelBuffer[c].get(outBuffer.getWritePointer(c), audioBufferNumSamples);
    }

    if (sensorToAudio->muteOutput)
        outBuffer.clear();
}

//==============================================================================
bool EnvironmentalInstrumentsAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* EnvironmentalInstrumentsAudioProcessor::createEditor()
{
    return new EnvironmentalInstrumentsAudioProcessorEditor (*this);
}

//==============================================================================
void EnvironmentalInstrumentsAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    juce::ignoreUnused (destData);
}

void EnvironmentalInstrumentsAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    juce::ignoreUnused (data, sizeInBytes);
}

void EnvironmentalInstrumentsAudioProcessor::setEditor(EnvironmentalInstrumentsAudioProcessorEditor *editor)
{
    pluginEditor = editor;
}

void EnvironmentalInstrumentsAudioProcessor::destroyEditor()
{
    pluginEditor = nullptr;
}

void EnvironmentalInstrumentsAudioProcessor::logMessage(const juce::String &message)
{
    juce::ScopedLock lock(logLock);
    // append message to UI log text
    uiState.logText += message + "\n";
    // log to editor if exists
    if (pluginEditor) pluginEditor->logMessage(message);
}

void EnvironmentalInstrumentsAudioProcessor::updateJoyConConnectionStatus(const bool leftJC, const bool rightJC)
{
    uiState.lConnected = leftJC;
    uiState.rConnected = rightJC;
    if (pluginEditor) pluginEditor->showJCConnectionStatus();
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EnvironmentalInstrumentsAudioProcessor();
}
