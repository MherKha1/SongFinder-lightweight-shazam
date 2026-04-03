/**
 * @file App.cpp
 * @brief Implementation of the controller App class
 * 
 * This file includes the full implementation of the App class
 * that acts as the controller between the GUI and the other modules.
 * It directs flow throughout the program.
 * @version 2.3
 * @author Ashley Ramsey
 * @author Sachin Singh
*/

#include "App.h"

#include <algorithm>
#include <cmath>

namespace {

/**
 * @brief Normalizes audio samples when their peak amplitude is too low.
 * 
 * First inspect the absolute peak of the input buffer and when needed, scale the samples upward
 * so the loudest sample reaches a target peak amplitude. If the signals are already loud enough, 
 * samples are returned unchanged.
 *
 * @param samples Input audio samples to inspect and potentially normalize
 * @return A normalized copy of samples if threshold isn't met
 * @return Original copy of samples if threshold is met
 */
std::vector<double> normalizeSamples(const std::vector<double>& samples) {
    double maxAbs = 0.0;
    for (double sample : samples) {
        maxAbs = std::max(maxAbs, std::abs(sample));
    }

    if (maxAbs <= 1e-9) {
        return {};
    }

    const double targetPeak = 0.95;
    const double gain = targetPeak / maxAbs;

    if (gain <= 1.0) {
        return samples;
    }

    std::vector<double> normalized(samples);
    for (double& sample : normalized) {
        sample *= gain;
    }

    return normalized;
}

/**
 * @brief Generates fingerprints from audio samples using progressively relaxed fallback steps.
 * 
 * First attempts to generate fingerprints with the regular FingerPrinter. If no
 * fingerprints are produced, it will try again using normalized samples.
 * If that still fails, it will create a more relaxed FingerPrinter with
 * a lower peak threshold for one final attempt. This helps to improve more
 * quiet or difficult samples.
 *
 * @param fingerPrinter Default FingerPrinter instance
 * @param audioSamples Raw audio samples to fingerprint
 * @return A vector of generated fingerprints
 * @return An empty vector if all fingerprinting attempts fail.
 */
std::vector<Fingerprint> createFingerprintsWithFallback(const FingerPrinter& fingerPrinter,
                                                        const std::vector<double>& audioSamples) {

    std::vector<double> normalizedSamples = normalizeSamples(audioSamples);
    if (normalizedSamples.empty()) {
        return {};
    }
        std::vector<Fingerprint> fingerprints = fingerPrinter.createFingerprints(normalizedSamples);
    if (!fingerprints.empty()) {
        return fingerprints;
    }

    fingerprints = fingerPrinter.createFingerprints(normalizedSamples);
    if (!fingerprints.empty()) {
        return fingerprints;
    }

    const double relaxedThreshold = std::max(1.0, fingerPrinter.getPeakThreshold() * 0.25);
    FingerPrinter relaxedFingerPrinter(
        fingerPrinter.getFrameSize(),
        fingerPrinter.getHopSize(),
        relaxedThreshold,
        fingerPrinter.getNeighborhoodTimeRadius(),
        fingerPrinter.getNeighborhoodFrequencyRadius(),
        fingerPrinter.getTargetZoneTimeOffset(),
        fingerPrinter.getTargetZoneTimeWidth(),
        fingerPrinter.getTargetZoneFrequencyWidth(),
        fingerPrinter.getMaxPairsPerPeak()
    );

    return relaxedFingerPrinter.createFingerprints(normalizedSamples);
}

}  // namespace

/**
 * @class App
 * @brief Coordinates microphone capture, fingerprinting, and database lookups.
 * 
 * App acts as the controller between a UI layer and the project services.
 * It owns the recorder, fingerprinter, and database handler
 * objects and exposes operations the UI can trigger.
 * 
 * @param databasePath string containing the path to the database.
 */
App::App(const std::string& databasePath)
    : databasePath_(databasePath), //Path to database
      databaseHandler_(), //Database handler object
      fingerPrinter_(), //Fingerprinter object
      microphoneRecorder_(), //Microphone recorder object
      initialized_(false), //Boolean true or false to determine if it has been initialized
      recordingInProgress_(false), //Boolean determining if recording is occurring
      lastError_("") { //String containing the last error message
}

/**
 * @brief Initializes all componenets needed to run the app, records errors that occur
 * 
 * Will attempt to intialize the database handler and microphone recorder repsectively. If one or both fail to be initialized
 * an error message will be recorded
 * 
 * @return true if all aspects have been initialized
 * @return false if not all aspects have been initialized
*/
bool App::initialize() {
    if (initialized_) {
        return true;
    }

    if (!databaseHandler_.connect(databasePath_)) {
        setError("Failed to connect to database: " + databasePath_);
        return false;
    }

    if (!microphoneRecorder_.initialize()) {
        setError(std::string("Failed to initialize microphone recorder: ") +
                 microphoneRecorder_.getLastError());
        databaseHandler_.disconnect();
        return false;
    }

    initialized_ = true;
    lastError_.clear();
    return true;
}

/**
 * @brief Will shutdown components of the app
 * 
 * Will first beging shutting down the microphone recorder, and will stop it if it is currently recording, then will
 * shutdown the database handler as well and will finally set the intialized state to be false.
*/
void App::shutdown() {
    if (recordingInProgress_) {
        microphoneRecorder_.stopRecording();
        recordingInProgress_ = false;
    }

    microphoneRecorder_.shutdown();
    databaseHandler_.disconnect();
    initialized_ = false;
}

/**
 * @brief Begins the microphone recorder
 * 
 * Ensures that all comonents are intialized, then will check to see if the microphone is recording or not, if it isn't recording
 * yet, it will begin recording, and if an error is encountered, then it will record the error message.
 * 
 * @return true if recording has started
 * @return false if recording has not started
*/
bool App::startRecording() {
    if (!initialized_ && !initialize()) {
        return false;
    }

    if (recordingInProgress_) {
        lastError_.clear();
        return true;
    }

    if (!microphoneRecorder_.startRecording()) {
        setError(std::string("Failed to start recording: ") +
                 microphoneRecorder_.getLastError());
        return false;
    }

    recordingInProgress_ = true;
    lastError_.clear();
    return true;
}

/**
 * @brief Stops recording
 * 
 * Ensure everything has been intiaized, ensure that recording is actually running, if both conditions are true, it will return true
 * and will stop the recorder from recording
 * 
 * @return true if audio has stopped recording
 * @return false if audio has not stopped recording
*/
bool App::stopRecording() {
    if (!initialized_ && !initialize()) {
        return false;
    }

    if (!recordingInProgress_) {
        setError("Recording has not been started.");
        return false;
    }

    microphoneRecorder_.stopRecording();
    recordingInProgress_ = false;
    lastError_.clear();
    return true;
}

/**
 * @brief Will stop recording and search for the song
 * 
 * First after ensuring that everything is initialized and the recording is actually on, it will then stop the recording and
 * call the other method with the samples that were obtained from the song
 * 
 * @param matchedSong
*/
bool App::stopRecordingAndIdentify(Song& matchedSong) {
    if (!initialized_ && !initialize()) {
        return false;
    }

    if (!recordingInProgress_) {
        setError("Recording has not been started.");
        return false;
    }

    microphoneRecorder_.stopRecording();
    recordingInProgress_ = false;

    std::vector<double> samples = getRecordedSamples();
    if (samples.empty()) {
        setError("Recording completed, but the microphone buffer is empty.");
        return false;
    }

    return identifySongFromSamples(samples, matchedSong);
}

/**
 * @brief Will identify songs from a given sample of a song
 * 
 * First we will ensure everything has been intialized and there is actualy audio samples to test.
 * We will then fingerprint the song using the fingerprinter object
 * After that we will use the databasehandler to run a check on the database for the current song samples
 * Finally, we will ensure that no corrupt data was found and will have the matchedSong address
 * 
 * @param audioSamples The audio samples we are checking
 * @param matchedSong The matched song if one is found
*/
bool App::identifySongFromSamples(const std::vector<double>& audioSamples, Song& matchedSong) {
    if (!initialized_ && !initialize()) {
        return false;
    }

    if (audioSamples.empty()) {
        setError("Audio sample buffer is empty.");
        return false;
    }

    if (audioSamples.size() < static_cast<std::size_t>(fingerPrinter_.getFrameSize())) {
        setError("Recording is too short. Please record at least one second of audio.");
        return false;
    }

    std::vector<Fingerprint> fingerprints =
        createFingerprintsWithFallback(fingerPrinter_, audioSamples);
    if (fingerprints.empty()) {
        setError("No fingerprints were generated. Try recording longer, louder audio.");
        return false;
    }

    std::vector<int> matches = databaseHandler_.findMatches(fingerprints);
    if (matches.empty()) {
        setError("No database match was found.");
        return false;
    }

    matchedSong = databaseHandler_.getSongDetails(matches.front());
    if (matchedSong.getID() < 0) {
        setError("A match was found, but song metadata could not be loaded.");
        return false;
    }

    lastError_.clear();
    return true;
}

/**
 * @brief Adds a song to the database
 * 
 * After ensuring that all components are intialized and that we have title, artist, and actual samples from the song
 * we will use the database handler to add the song to the database
 * 
 * @param title Title of the song to add
 * @param artist Title of the artist to add
 * @param audioSamples Audio samples from the song we want to add
*/
bool App::addSongToDatabase(const std::string& title,
                            const std::string& artist,
                            const std::vector<double>& audioSamples) {
    if (!initialized_ && !initialize()) {
        return false;
    }

    if (title.empty() || artist.empty()) {
        setError("Song title and artist are required.");
        return false;
    }

    if (audioSamples.empty()) {
        setError("Audio sample buffer is empty.");
        return false;
    }

    if (audioSamples.size() < static_cast<std::size_t>(fingerPrinter_.getFrameSize())) {
        setError("Recording is too short. Please record at least one second of audio.");
        return false;
    }

    std::vector<Fingerprint> fingerprints =
        createFingerprintsWithFallback(fingerPrinter_, audioSamples);
    if (fingerprints.empty()) {
        setError("No fingerprints were generated. Try recording longer, louder audio.");
        return false;
    }

    int songID = databaseHandler_.addSong(title, artist);
    if (songID < 0) {
        setError("Failed to insert song metadata into the database.");
        return false;
    }

    databaseHandler_.addFingerprints(fingerprints, songID);
    lastError_.clear();
    return true;
}

/**
 * @brief Method that will stop recording and add a song to the database
 * 
 * After ensuring that all components have been intialized, we will stop the recorrding and take the samples provided from the recording
 * and add them to the database
 * 
 * @param title Title of the song to add
 * @param artist Title of the artist of the song to add
*/
bool App::stopRecordingAndAddSong(const std::string& title, const std::string& artist) {
    if (!initialized_ && !initialize()) {
        return false;
    }

    if (!recordingInProgress_) {
        setError("Recording has not been started.");
        return false;
    }

    microphoneRecorder_.stopRecording();
    recordingInProgress_ = false;

    std::vector<double> samples = getRecordedSamples();
    if (samples.empty()) {
        setError("Recording completed, but the microphone buffer is empty.");
        return false;
    }

    return addSongToDatabase(title, artist, samples);
}

/**
 * @brief Returns true/false depending on the initialized state of the app class
 * 
 * @return True if components have been intialized
 * @return False if components have not been initialized
*/
bool App::isInitialized() const {
    return initialized_;
}

/**
 * @brief Returns true or false depending on if the microphone recorder is recording or not
 * 
 * @return True if the microphone recorder is recordinng
 * @return False if the microphone recorder is not recording
*/
bool App::isRecording() const {
    return recordingInProgress_;
}

/**
 * @brief Returns a list of selectable microphones.
 *
 * @return available microphone devices from PortAudio
 */
std::vector<MicrophoneRecorder::MicrophoneDevice> App::listAvailableMicrophones() {
    std::vector<MicrophoneRecorder::MicrophoneDevice> microphones =
        microphoneRecorder_.listAvailableMicrophones();

    if (microphones.empty()) {
        setError(std::string("Failed to list microphones: ") + microphoneRecorder_.getLastError());
    } else {
        lastError_.clear();
    }

    return microphones;
}

/**
 * @brief Selects a microphone device by PortAudio index.
 *
 * @param deviceIndex PortAudio device index
 * @return true if selection succeeds
 * @return false otherwise
 */
bool App::selectMicrophone(int deviceIndex) {
    if (!microphoneRecorder_.selectMicrophone(deviceIndex)) {
        setError(std::string("Failed to select microphone: ") + microphoneRecorder_.getLastError());
        return false;
    }

    lastError_.clear();
    return true;
}

/**
 * @brief Returns the name of the currently selected microphone.
 *
 * @return selected microphone name
 */
const char* App::getSelectedMicrophoneName() const {
    return microphoneRecorder_.getSelectedMicrophoneName();
}

/**
 * @brief returns the last error produced by the class
 * 
 * @return constant string value containing the last produced error message
*/
const std::string& App::getLastError() const {
    return lastError_;
}

/**
 * @brief Take microphone's internal buffer and convert it to a vector<double>
 * 
 * @return returns the vector<double> of samples
*/
std::vector<double> App::getRecordedSamples() const {
    const std::vector<float>& recordedBuffer = microphoneRecorder_.getBuffer();
    std::vector<double> samples;
    samples.reserve(recordedBuffer.size());

    for (float sample : recordedBuffer) {
        samples.push_back(static_cast<double>(sample));
    }

    return samples;
}

/**
 * @brief wil set the last error message
 * 
 * @param message Error message to be set as the last error message
*/
void App::setError(const std::string& message) {
    lastError_ = message;
}
