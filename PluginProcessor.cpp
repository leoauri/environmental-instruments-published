#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "MovementIn.h"
#include "SensorToAudio.cpp"
#include "BinaryData.h"

//==============================================================================
EnvironmentalInstrumentsAudioProcessor::EnvironmentalInstrumentsAudioProcessor()
    : AudioProcessor (BusesProperties()
                    //    .withInput  ("Input",  juce::AudioChannelSet::mono(), true)
                       .withOutput ("Output", juce::AudioChannelSet::mono(), true)
                       ),
    movementIn(std::make_unique<MovementIn>(*this)),
    sensorToAudio(std::make_unique<SensorToAudio>(*movementIn)),
    inputAvailableLock(0), outputAvailableLock(1)
{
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

//==============================================================================
void EnvironmentalInstrumentsAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // pre-playback initialisation
    // Load model
    if (backend->load(
        BinaryData::cornellbird_causal_epoch373_0_99_ts, 
        BinaryData::cornellbird_causal_epoch373_0_99_tsSize
    ))
        logMessage("Model load error.");
    else
        logMessage("Model loaded.");

    backend->prepare(getTotalNumOutputChannels(), "decode");

    // Pre-allocate sensor audio buffer
    sensorAudio.setSize(16, static_cast<size_t>(samplesPerBlock));

    // start filling circular buffer with sensor data
    sensorToAudio->prepareToPlay(sampleRate, samplesPerBlock);
}

void EnvironmentalInstrumentsAudioProcessor::releaseResources()
{
    sensorToAudio->stopPolling();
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

void EnvironmentalInstrumentsAudioProcessor::processBlock (juce::AudioBuffer<float>& outBuffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    sensorToAudio->startPolling();

    int n_samples = outBuffer.getNumSamples();
    // fetch sensor data from SensorToAudio
    sensorToAudio->readBuffer(sensorAudio, n_samples);

    std::vector<float*> inBuffersPts;
    std::vector<float*> outBuffersPts;

    // Fill inBuffersPts with pointers to the buffer's data
    for (int channel = 0; channel < sensorAudio.getNumChannels(); ++channel)
    {
        inBuffersPts.push_back(const_cast<float*>(sensorAudio.getReadPointer(channel)));
    }

    // Fill outBuffersPts with pointers to the buffer's data
    for (int channel = 0; channel < outBuffer.getNumChannels(); ++channel)
    {
        outBuffersPts.push_back(outBuffer.getWritePointer(channel));
    }

    backend->perform(inBuffersPts, outBuffersPts, n_samples, "decode", 1);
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
