/**
 * @file MicrophoneRecorder.cpp
 * @brief Implementation of the MicrophoneRecorder class.
 *
 * This file implements the functionality required to capture audio
 * from a system microphone using the PortAudio library. The recorded
 * audio samples are stored in an internal buffer for later processing.
 * @version 1.2
 * @author Alaan Ismail
 */

#include "MicrophoneRecorder.h"

#include <array>
#include <cmath>
#if defined(__linux__)
#include <cstdio>
#include <regex>
#include <unordered_map>
#endif

namespace {

std::string noMicrophoneMessage() {
#if defined(__APPLE__)
    return "No microphone available. On macOS, allow microphone access for your terminal in "
           "System Settings > Privacy & Security > Microphone.";
#else
    return "No microphone available";
#endif
}

}  // namespace

/**
 * @brief Constructs a MicrophoneRecorder object.
 *
 * Initializes internal variables and sets default states
 * for the audio stream and device configuration.
 */
MicrophoneRecorder::MicrophoneRecorder()
    : stream_(nullptr),
      inputDevice_(paNoDevice),
      recording_(false),
      initialized_(false),
      selectedMicName_("None"),
      lastError_("No error") {
}

/**
 * @brief Destructor for MicrophoneRecorder.
 *
 * Ensures that the audio system is properly shut down and
 * any active recording stream is closed.
 */
MicrophoneRecorder::~MicrophoneRecorder() {
    shutdown();
}

/**
 * @brief Initializes the PortAudio system and detects a microphone.
 *
 * This function initializes PortAudio and attempts to locate the
 * system's default input device (microphone).
 *
 * @return true if initialization and microphone detection succeed
 * @return false if initialization fails or no microphone is found
 */
bool MicrophoneRecorder::initialize() {
    if (!initializePortAudio()) {
        return false;
    }

    if (inputDevice_ != paNoDevice) {
        const PaDeviceInfo* selectedInfo = Pa_GetDeviceInfo(inputDevice_);
        if (selectedInfo != nullptr && selectedInfo->maxInputChannels > 0) {
            selectedMicName_ = (selectedInfo->name != nullptr) ? selectedInfo->name : "Unknown";
            lastError_ = "No error";
            return true;
        }

        inputDevice_ = paNoDevice;
        selectedMicName_ = "None";
    }

    if (!findDefaultMicrophone()) {
        lastError_ = noMicrophoneMessage();
        return false;
    }

    lastError_ = "No error";
    return true;
}

/**
 * @brief Returns all currently available input microphones.
 *
 * @return vector of selectable microphone devices
 */
std::vector<MicrophoneRecorder::MicrophoneDevice> MicrophoneRecorder::listAvailableMicrophones() {
    std::vector<MicrophoneDevice> microphones;

    if (!initializePortAudio()) {
        return microphones;
    }

    const int deviceCount = Pa_GetDeviceCount();
    if (deviceCount < 0) {
        lastError_ = Pa_GetErrorText(deviceCount);
        return microphones;
    }

    const PaDeviceIndex defaultInputDevice = Pa_GetDefaultInputDevice();

#if defined(__linux__)
    std::unordered_map<std::string, int> portAudioInputByName;
    for (int index = 0; index < deviceCount; ++index) {
        const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(index);
        if (deviceInfo == nullptr || deviceInfo->maxInputChannels < 1 || deviceInfo->name == nullptr) {
            continue;
        }

        portAudioInputByName.emplace(deviceInfo->name, index);
    }

    FILE* arecordPipe = popen("arecord -l 2>/dev/null", "r");
    if (arecordPipe != nullptr) {
        const std::regex deviceLinePattern(
            R"(^\s*card\s+(\d+):\s+[^\[]+\[([^\]]+)\],\s*device\s+(\d+):\s+[^\[]+\[([^\]]+)\])"
        );

        char buffer[1024];
        while (fgets(buffer, sizeof(buffer), arecordPipe) != nullptr) {
            std::smatch match;
            const std::string line(buffer);

            if (!std::regex_search(line, match, deviceLinePattern) || match.size() < 5) {
                continue;
            }

            const std::string cardNumber = match[1].str();
            const std::string cardName = match[2].str();
            const std::string deviceNumber = match[3].str();
            const std::string deviceName = match[4].str();

            const std::string normalizedPortAudioName =
                cardName + ": " + deviceName + " (hw:" + cardNumber + "," + deviceNumber + ")";

            const auto it = portAudioInputByName.find(normalizedPortAudioName);
            if (it == portAudioInputByName.end()) {
                continue;
            }

            bool alreadyAdded = false;
            for (const MicrophoneDevice& existing : microphones) {
                if (existing.deviceIndex == it->second) {
                    alreadyAdded = true;
                    break;
                }
            }

            if (alreadyAdded) {
                continue;
            }

            MicrophoneDevice microphone;
            microphone.deviceIndex = it->second;
            microphone.name = normalizedPortAudioName;
            microphone.isDefault = (it->second == defaultInputDevice);
            microphones.push_back(microphone);
        }

        pclose(arecordPipe);

        if (!microphones.empty()) {
            lastError_ = "No error";
            return microphones;
        }
    }
#endif

    for (int index = 0; index < deviceCount; ++index) {
        const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(index);
        if (deviceInfo == nullptr || deviceInfo->maxInputChannels < 1) {
            continue;
        }

        std::string deviceName = (deviceInfo->name != nullptr) ? deviceInfo->name : "Unknown";
#if defined(__APPLE__)
        const PaHostApiInfo* hostApiInfo = Pa_GetHostApiInfo(deviceInfo->hostApi);
        if (hostApiInfo != nullptr && hostApiInfo->name != nullptr) {
            deviceName += " (";
            deviceName += hostApiInfo->name;
            deviceName += ")";
        }
#endif

        MicrophoneDevice microphone;
        microphone.deviceIndex = index;
        microphone.name = deviceName;
        microphone.isDefault = (index == defaultInputDevice);
        microphones.push_back(microphone);
    }

    if (microphones.empty()) {
        lastError_ = noMicrophoneMessage();
    } else {
        lastError_ = "No error";
    }

    return microphones;
}

/**
 * @brief Selects a microphone by PortAudio device index.
 *
 * @param deviceIndex PortAudio input device index
 * @return true if selection succeeds
 * @return false if the index is invalid or device is not an input
 */
bool MicrophoneRecorder::selectMicrophone(int deviceIndex) {
    if (recording_) {
        lastError_ = "Cannot change microphone while recording.";
        return false;
    }

    if (!initializePortAudio()) {
        return false;
    }

    const int deviceCount = Pa_GetDeviceCount();
    if (deviceCount < 0) {
        lastError_ = Pa_GetErrorText(deviceCount);
        return false;
    }

    if (deviceIndex < 0 || deviceIndex >= deviceCount) {
        lastError_ = "Invalid microphone selection.";
        return false;
    }

    const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(deviceIndex);
    if (deviceInfo == nullptr || deviceInfo->maxInputChannels < 1) {
        lastError_ = "Selected device is not a valid microphone.";
        return false;
    }

    inputDevice_ = deviceIndex;
    selectedMicName_ = (deviceInfo->name != nullptr) ? deviceInfo->name : "Unknown";
    lastError_ = "No error";
    return true;
}

/**
 * @brief Finds and selects the system's default microphone.
 *
 * Uses the PortAudio API to retrieve the default input device.
 *
 * @return true if a valid microphone is found
 * @return false if no suitable input device exists
 */
bool MicrophoneRecorder::findDefaultMicrophone() {

    inputDevice_ = Pa_GetDefaultInputDevice();

    if (inputDevice_ == paNoDevice) {
        selectedMicName_ = "None";
        return false;
    }

    const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(inputDevice_);

    if (deviceInfo == nullptr || deviceInfo->maxInputChannels < 1) {
        selectedMicName_ = "None";
        return false;
    }

    selectedMicName_ = (deviceInfo->name != nullptr) ? deviceInfo->name : "Unknown";
    return true;
}

/**
 * @brief Initializes PortAudio once for this recorder instance.
 *
 * @return true if PortAudio is initialized
 * @return false if initialization fails
 */
bool MicrophoneRecorder::initializePortAudio() {
    if (initialized_) {
        return true;
    }

    const PaError err = Pa_Initialize();
    if (err != paNoError) {
        lastError_ = Pa_GetErrorText(err);
        return false;
    }

    initialized_ = true;
    return true;
}

/**
 * @brief Checks whether a microphone is available.
 *
 * Verifies that the recorder has been initialized and
 * that the selected input device supports at least one channel.
 *
 * @return true if a microphone is available
 * @return false otherwise
 */
bool MicrophoneRecorder::microphoneAvailable() const {

    if (!initialized_) {
        return false;
    }

    if (inputDevice_ == paNoDevice) {
        return false;
    }

    const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(inputDevice_);

    return (deviceInfo != nullptr && deviceInfo->maxInputChannels > 0);
}

/**
 * @brief Starts recording audio from the microphone.
 *
 * Opens a PortAudio input stream and begins capturing audio samples.
 * Captured samples will be written to the internal buffer.
 *
 * @return true if recording successfully starts
 * @return false if recording fails
 */
bool MicrophoneRecorder::startRecording() {

    if (!initialized_) {
        lastError_ = "Recorder not initialized";
        return false;
    }

    if (!microphoneAvailable()) {
        lastError_ = noMicrophoneMessage();
        return false;
    }

    if (recording_) {
        return true;
    }

    audioBuffer_.clear();

    const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(inputDevice_);

    if (deviceInfo == nullptr) {
        lastError_ = "Failed to get microphone device info";
        return false;
    }

    PaStreamParameters inputParams{};
    inputParams.device = inputDevice_;
    inputParams.channelCount = kChannels;
    inputParams.sampleFormat = paFloat32;
    inputParams.suggestedLatency = deviceInfo->defaultLowInputLatency;
    inputParams.hostApiSpecificStreamInfo = nullptr;

    double selectedSampleRate = kSampleRate;
    bool supportedSampleRateFound = false;

    const std::array<double, 6> sampleRateCandidates = {
        kSampleRate,
        (deviceInfo->defaultSampleRate > 0.0 ? deviceInfo->defaultSampleRate : kSampleRate),
        48000.0,
        32000.0,
        16000.0,
        8000.0
    };

    std::vector<double> checkedSampleRates;
    checkedSampleRates.reserve(sampleRateCandidates.size());

    for (double candidateRate : sampleRateCandidates) {
        bool alreadyChecked = false;
        for (double checkedRate : checkedSampleRates) {
            if (std::fabs(checkedRate - candidateRate) < 1.0) {
                alreadyChecked = true;
                break;
            }
        }

        if (alreadyChecked || candidateRate <= 0.0) {
            continue;
        }

        checkedSampleRates.push_back(candidateRate);

        if (Pa_IsFormatSupported(&inputParams, nullptr, candidateRate) == paFormatIsSupported) {
            selectedSampleRate = candidateRate;
            supportedSampleRateFound = true;
            break;
        }
    }

    if (!supportedSampleRateFound) {
        lastError_ = "No supported sample rate for selected microphone.";
        return false;
    }

    PaError err = Pa_OpenStream(
        &stream_,
        &inputParams,
        nullptr,
        selectedSampleRate,
        kFramesPerBuffer,
        paClipOff,
        &MicrophoneRecorder::audioCallback,
        this
    );

    if (err != paNoError) {
        lastError_ = Pa_GetErrorText(err);
        stream_ = nullptr;
        return false;
    }

    err = Pa_StartStream(stream_);

    if (err != paNoError) {
        lastError_ = Pa_GetErrorText(err);
        Pa_CloseStream(stream_);
        stream_ = nullptr;
        return false;
    }

    recording_ = true;

    return true;
}

/**
 * @brief Stops recording audio.
 *
 * Stops and closes the active PortAudio stream.
 */
void MicrophoneRecorder::stopRecording() {

    if (!stream_) {
        recording_ = false;
        return;
    }

    recording_ = false;

    PaError err = Pa_StopStream(stream_);

    if (err != paNoError) {
        lastError_ = Pa_GetErrorText(err);
    }

    err = Pa_CloseStream(stream_);

    if (err != paNoError) {
        lastError_ = Pa_GetErrorText(err);
    }

    stream_ = nullptr;
}

/**
 * @brief Shuts down the audio system.
 *
 * Stops any active recording and terminates PortAudio.
 */
void MicrophoneRecorder::shutdown() {

    if (stream_) {
        stopRecording();
    }

    if (initialized_) {
        Pa_Terminate();
        initialized_ = false;
    }
}

/**
 * @brief Returns the buffer containing recorded audio samples.
 *
 * @return reference to the audio sample buffer
 */
const std::vector<float>& MicrophoneRecorder::getBuffer() const {
    return audioBuffer_;
}

/**
 * @brief Indicates whether recording is currently active.
 *
 * @return true if recording
 * @return false otherwise
 */
bool MicrophoneRecorder::isRecording() const {
    return recording_;
}

/**
 * @brief Returns the name of the selected microphone.
 *
 * @return microphone device name
 */
const char* MicrophoneRecorder::getSelectedMicrophoneName() const {
    return selectedMicName_.c_str();
}

/**
 * @brief Returns the most recent error message.
 *
 * @return error message string
 */
const char* MicrophoneRecorder::getLastError() const {
    return lastError_.c_str();
}

/**
 * @brief PortAudio callback used to capture incoming audio samples.
 *
 * This function is automatically called by PortAudio whenever new
 * audio frames are available from the microphone.
 *
 * The captured audio data is appended to the internal buffer.
 *
 * @param inputBuffer pointer to incoming microphone samples
 * @param outputBuffer unused output buffer
 * @param framesPerBuffer number of audio frames provided
 * @param timeInfo timing information from PortAudio
 * @param statusFlags status flags describing stream state
 * @param userData pointer to the MicrophoneRecorder instance
 *
 * @return paContinue to continue recording
 */
int MicrophoneRecorder::audioCallback(const void* inputBuffer,
                                      void* outputBuffer,
                                      unsigned long framesPerBuffer,
                                      const PaStreamCallbackTimeInfo* timeInfo,
                                      PaStreamCallbackFlags statusFlags,
                                      void* userData) {

    (void)outputBuffer;
    (void)timeInfo;
    (void)statusFlags;

    auto* recorder = static_cast<MicrophoneRecorder*>(userData);

    if (!recorder->recording_) {
        return paContinue;
    }

    const float* input = static_cast<const float*>(inputBuffer);

    if (input != nullptr) {

        recorder->audioBuffer_.insert(
            recorder->audioBuffer_.end(),
            input,
            input + framesPerBuffer * kChannels
        );
    }

    return paContinue;
}
