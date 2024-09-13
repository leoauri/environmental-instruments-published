#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "MovementIn.h"
#include "BinaryData.h"

//==============================================================================
EnvironmentalInstrumentsAudioProcessor::EnvironmentalInstrumentsAudioProcessor()
    : AudioProcessor (BusesProperties()
                    //    .withInput  ("Input",  juce::AudioChannelSet::mono(), true)
                       .withOutput ("Output", juce::AudioChannelSet::mono(), true)
                       ),
    movementIn(std::make_unique<MovementIn>(*this))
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
    // Use this method as the place to do any pre-playback
    // initialisation that you need..
    juce::ignoreUnused (sampleRate, samplesPerBlock);

    // Load model
    if (backend->load(
        BinaryData::cornellbird_causal_epoch373_0_99_ts, 
        BinaryData::cornellbird_causal_epoch373_0_99_tsSize
    ))
        logMessage("Model load error.");
    else
        logMessage("Model loaded.");

    backend->prepare(getTotalNumOutputChannels(), "decode");
}

void EnvironmentalInstrumentsAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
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

    int n_samples = outBuffer.getNumSamples();
    // Construct dummy buffer of 16 channels, where the movement data would go
    juce::AudioBuffer<float> moveData(16, n_samples);
    moveData.clear();

    std::vector<float*> inBuffersPts;
    std::vector<float*> outBuffersPts;

    // Fill inBuffersPts with pointers to the buffer's data
    for (int channel = 0; channel < moveData.getNumChannels(); ++channel)
    {
        inBuffersPts.push_back(const_cast<float*>(moveData.getReadPointer(channel)));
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
    // if there is an editor, tell it to applyState
    if (pluginEditor) pluginEditor->applyState();
}

void EnvironmentalInstrumentsAudioProcessor::updateLeftJoyConStatus(const bool connected)
{
    uiState.lConnected = connected;
    if (pluginEditor) pluginEditor->applyState();
}

void EnvironmentalInstrumentsAudioProcessor::updateRightJoyConStatus(const bool connected)
{
    uiState.rConnected = connected;
    if (pluginEditor) pluginEditor->applyState();
}

void EnvironmentalInstrumentsAudioProcessor::showMovementData(const SensorData leftJoyConData, const SensorData rightJoyConData)
{
    uiState.lMovement = leftJoyConData;
    uiState.rMovement = rightJoyConData;
    if (pluginEditor) pluginEditor->applyState();
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EnvironmentalInstrumentsAudioProcessor();
}
