/**
 * @file MicrophoneRecorder.h
 * @brief Defines the MicrophoneRecorder class used for capturing audio from a microphone.
 *
 * This module provides functionality to initialize the PortAudio system,
 * detect microphone availability, start and stop audio recording, and
 * store captured samples in a buffer for later analysis.
 *
 * @version 1.2
 * @author Alaan Imsail
 */

#ifndef MICROPHONE_RECORDER_H
#define MICROPHONE_RECORDER_H

#include <atomic>
#include <string>
#include <vector>
#include <portaudio.h>

/**
 * @class MicrophoneRecorder
 * @brief Handles microphone recording and audio buffering.
 *
 * The MicrophoneRecorder class encapsulates all interactions with the
 * PortAudio API. It manages initialization, device detection,
 * recording control, and storage of captured audio samples.
 */
class MicrophoneRecorder {
public:
    /**
     * @brief Represents one selectable microphone device.
     */
    struct MicrophoneDevice {
        int deviceIndex;
        std::string name;
        bool isDefault;
    };


    /**
     * @brief Constructs a new MicrophoneRecorder object.
     */
    MicrophoneRecorder();

    /**
     * @brief Destroys the MicrophoneRecorder object.
     *
     * Ensures that recording is stopped and PortAudio is properly terminated.
     */
    ~MicrophoneRecorder();

    /**
     * @brief Initializes the PortAudio system and detects a microphone.
     *
     * @return true if initialization succeeds
     * @return false if initialization fails or no microphone is found
     */
    bool initialize();

    /**
     * @brief Returns all currently available input microphones.
     *
     * @return vector of selectable microphone devices
     */
    std::vector<MicrophoneDevice> listAvailableMicrophones();

    /**
     * @brief Selects a microphone by PortAudio device index.
     *
     * @param deviceIndex PortAudio input device index
     * @return true if selection succeeds
     * @return false if the index is invalid or device is not an input
     */
    bool selectMicrophone(int deviceIndex);

    /**
     * @brief Checks whether a microphone is available.
     *
     * @return true if a valid microphone exists
     * @return false otherwise
     */
    bool microphoneAvailable() const;

    /**
     * @brief Starts capturing audio from the microphone.
     *
     * Audio samples will be written into the internal buffer.
     *
     * @return true if recording successfully starts
     * @return false if recording fails
     */
    bool startRecording();

    /**
     * @brief Stops recording audio.
     *
     * The audio stream is closed and recording state is reset.
     */
    void stopRecording();

    /**
     * @brief Terminates PortAudio and releases resources.
     */
    void shutdown();

    /**
     * @brief Returns the recorded audio buffer.
     *
     * @return const std::vector<float>& reference to the audio sample buffer
     */
    const std::vector<float>& getBuffer() const;

    /**
     * @brief Checks whether recording is currently active.
     *
     * @return true if recording
     * @return false otherwise
     */
    bool isRecording() const;

    /**
     * @brief Returns the name of the selected microphone.
     *
     * @return const char* microphone name
     */
    const char* getSelectedMicrophoneName() const;

    /**
     * @brief Returns the most recent error message.
     *
     * @return const char* error description
     */
    const char* getLastError() const;

private:

    /**
     * @brief PortAudio stream pointer.
     */
    PaStream* stream_;

    /**
     * @brief Selected input device index.
     */
    PaDeviceIndex inputDevice_;

    /**
     * @brief Buffer storing recorded audio samples.
     */
    std::vector<float> audioBuffer_;

    /**
     * @brief Indicates whether recording is active.
     */
    std::atomic<bool> recording_;

    /**
     * @brief Indicates whether PortAudio has been initialized.
     */
    bool initialized_;

    /**
     * @brief Name of the selected microphone.
     */
    std::string selectedMicName_;

    /**
     * @brief Last recorded error message.
     */
    std::string lastError_;

    /**
     * @brief Audio sample rate.
     */
    static constexpr double kSampleRate = 44100.0;

    /**
     * @brief Frames processed per audio callback.
     */
    static constexpr unsigned long kFramesPerBuffer = 256;

    /**
     * @brief Number of audio channels.
     */
    static constexpr int kChannels = 1;

    /**
     * @brief Finds and selects the default microphone device.
     *
     * @return true if a microphone is found
     * @return false otherwise
     */
    bool findDefaultMicrophone();
    bool initializePortAudio();

    /**
     * @brief PortAudio callback function used to capture audio samples.
     *
     * This function is called automatically by the PortAudio engine
     * whenever audio input is available.
     *
     * @param inputBuffer pointer to microphone audio data
     * @param outputBuffer unused output buffer
     * @param framesPerBuffer number of frames available
     * @param timeInfo timing information from PortAudio
     * @param statusFlags stream status flags
     * @param userData pointer to MicrophoneRecorder instance
     *
     * @return paContinue to continue recording
     */
    static int audioCallback(
        const void* inputBuffer,
        void* outputBuffer,
        unsigned long framesPerBuffer,
        const PaStreamCallbackTimeInfo* timeInfo,
        PaStreamCallbackFlags statusFlags,
        void* userData
    );
};

#endif
