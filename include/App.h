/**
 * @file App.h
 * @brief Header of the controller App class
 * 
 * This file includes the header of the App class
 * that acts as the controller between the GUI and the other modules.
 * It directs flow throughout the program. This file outlines all methods
 * defined in the App.cpp file.
 * @version 1.2
 * @author Ashley Ramsey
 * @author Sachin Singh
*/
#pragma once

#include <string>
#include <vector>

#include "DatabaseHandler.h"
#include "FingerPrinter.h"
#include "MicrophoneRecorder.h"
#include "Song.h"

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
class App {
public:
    /**
     * @brief App constructor
     *
     * @param databasePath Path to the database file to use
     */
    explicit App(const std::string& databasePath = "songs.db");

    /**
     * @brief Initializes the microphone and database connection
     *
     * @return true if intialization was successful
     * @return false if any required subsystem fails to initialize
     */
    bool initialize();

    /**
     * @brief Shuts down the app
     */
    void shutdown();

    /**
     * @brief Starts microphone recording.
     *
     * This method is intended to be called by the UI when a user presses
     * on the record button in the UI. 
     *
     * @return true if recording started successfully
     * @return false otherwise
     */
    bool startRecording();

    /**
     * @brief Stops microphone recording
     *
     * @return true if recording was active and stopped successfully
     * @return false otherwise
     */
    bool stopRecording();

    /**
     * @brief Stops recording and searches for a matching son
     *
     * @param matchedSong Filled with the best match when one is found
     * @return true if a song match was found
     * @return false if capture, fingerprinting, or matching fails
     */
    bool stopRecordingAndIdentify(Song& matchedSong);

    /**
     * @brief Fingerprints the provided samples and searches the database
     *
     * @param audioSamples Audio samples
     * @param matchedSong Filled with the best match when one is found
     * @return true if a song match was found
     * @return false otherwise
     */
    bool identifySongFromSamples(const std::vector<double>& audioSamples, Song& matchedSong);

    /**
     * @brief Adds a song and its generated fingerprints to the database
     *
     * @param title Song title
     * @param artist Song artist
     * @param audioSamples Audio samples used to create fingerprints
     * @return true if the song and fingerprints were stored successfully
     * @return false otherwise
     */
    bool addSongToDatabase(const std::string& title,
                           const std::string& artist,
                           const std::vector<double>& audioSamples);

    /**
     * @brief Stops recording and stores the captured audio as a song fingerprint
     *
     * @param title Song title
     * @param artist Song artist
     * @return true if the song was added successfully
     * @return false otherwise
     */
    bool stopRecordingAndAddSong(const std::string& title, const std::string& artist);

    /**
     * @brief Returns whether initialize() has completed successfully
     *
     * @return true if the app is ready for use
     * @return false otherwise
     */
    bool isInitialized() const;

    /**
     * @brief Returns whether microphone capture is currently active
     *
     * @return true if the app is currently recording
     * @return false otherwise
     */
    bool isRecording() const;

    /**
     * @brief Returns a list of selectable microphones.
     *
     * @return available microphone devices from PortAudio
     */
    std::vector<MicrophoneRecorder::MicrophoneDevice> listAvailableMicrophones();

    /**
     * @brief Selects a microphone device by PortAudio index.
     *
     * @param deviceIndex PortAudio device index
     * @return true if selection succeeds
     * @return false otherwise
     */
    bool selectMicrophone(int deviceIndex);

    /**
     * @brief Returns the name of the currently selected microphone.
     *
     * @return selected microphone name
     */
    const char* getSelectedMicrophoneName() const;

    /**
     * @brief Returns the most recent error text set by the app
     *
     * @return Reference to the latest error message
     */
    const std::string& getLastError() const;

private:
    std::string databasePath_;
    DatabaseHandler databaseHandler_;
    FingerPrinter fingerPrinter_;
    MicrophoneRecorder microphoneRecorder_;
    bool initialized_;
    bool recordingInProgress_;
    std::string lastError_;

    /**
     * @brief Updates the app's latest error string
     *
     * @param message Error message to store
     */
    void setError(const std::string& message);

    /**
     * @brief Converts the current microphone buffer into double samples
     *
     * @return Recorded samples converted to double precision
     */
    std::vector<double> getRecordedSamples() const;
};
