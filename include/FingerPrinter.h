/**
 * @file FingerPrinter.h
 * @brief Declares the FingerPrinter class used for FFT-based acoustic fingerprint generation
 
 * @author Sachin Singh
 * @author Mher Khalatyan
 * @version 2.2
 */

#pragma once

#include <vector>
#include <fftw3.h>

#include "FingerPrint.h"
#include "Peak.h"

/**
 * @class FingerPrinter
 * @brief Generates acoustic fingerprints from raw audio samples
 *
 * The FingerPrinter class performs the main signal-processing pipeline for the
 * project: splitting audio into frames, applying windowing, computing FFT
 * magnitudes, detecting local peaks, and generating hash-based fingerprints
 * from anchor-target peak pairs.
 */
class FingerPrinter {
public:
    /**
     * @brief Constructs a FingerPrinter with the given processing parameters
     *
     * @param frameSize Number of samples in each FFT frame
     * @param hopSize Number of samples advanced between consecutive frames
     * @param peakThreshold Minimum magnitude required for a point to be considered a candidate peak
     * @param neighborhoodTimeRadius Time radius used when checking if a point is a local maximum
     * @param neighborhoodFrequencyRadius Frequency radius used when checking if a point is a local maximum
     * @param targetZoneTimeOffset Number of frames after an anchor peak before the target zone begins
     * @param targetZoneTimeWidth Width of the target zone in the time dimension
     * @param targetZoneFrequencyWidth Allowed frequency distance above and below an anchor peak for target pairing
     * @param maxPairsPerPeak Maximum number of fingerprint pairs generated from a single anchor peak
     *
     * @throws std::invalid_argument If any parameter is invalid
     */
    FingerPrinter(int frameSize = 2048,
                  int hopSize = 256,
                  double peakThreshold = 4.0,
                  int neighborhoodTimeRadius = 1,
                  int neighborhoodFrequencyRadius = 8,
                  int targetZoneTimeOffset = 1,
                  int targetZoneTimeWidth = 20,
                  int targetZoneFrequencyWidth = 100,
                  int maxPairsPerPeak = 5);


    /**
     * @brief Runs the complete fingerprinting pipeline on a block of audio samples
     *
     * @param audioSamples Raw time-domain audio samples
     * @return A vector of generated fingerprints
     */
    std::vector<Fingerprint> createFingerprints(const std::vector<double>& audioSamples) const;

    /**
     * @brief Computes a magnitude spectrogram from raw audio samples
     *
     * The input audio is divided into overlapping frames, windowed, and
     * transformed into the frequency domain using FFTW3.
     *
     * @param audioSamples Raw time-domain audio samples
     * @return A 2D vector representing the magnitude spectrogram
     *
     * @throws std::runtime_error If FFTW buffer allocation or FFT plan creation fails
     */
    std::vector<std::vector<double>> computeMagnitudeSpectrogram(const std::vector<double>& audioSamples) const;

    /**
     * @brief Detects strong local peaks in a spectrogram
     *
     * @param spectrogram Magnitude spectrogram to analyze
     * @return A vector of detected Peak objects
     */
    std::vector<Peak> findPeaks(const std::vector<std::vector<double>>& spectrogram) const;

    /**
     * @brief Generates fingerprint hashes by pairing anchor peaks with target peaks
     *
     * @param peaks Vector of detected spectrogram peaks
     * @return A vector of generated Fingerprint objects
     */
    std::vector<Fingerprint> generateHashes(const std::vector<Peak>& peaks) const;

    /**
     * @brief Returns the configured FFT frame size
     * @return Number of samples per frame
     */
    int getFrameSize() const;

    /**
     * @brief Returns the configured hop size
     * @return Number of samples advanced between frames
     */
    int getHopSize() const;

    /**
     * @brief Returns the peak detection threshold
     * @return Minimum magnitude required for peak detection
     */
    double getPeakThreshold() const;

    /**
     * @brief Returns the time radius used for local maximum checks
     * @return Time neighborhood radius
     */
    int getNeighborhoodTimeRadius() const;

    /**
     * @brief Returns the frequency radius used for local maximum checks
     * @return Frequency neighborhood radius
     */
    int getNeighborhoodFrequencyRadius() const;

    /**
     * @brief Returns the time offset where the target zone begins
     * @return Target zone start offset in frames
     */
    int getTargetZoneTimeOffset() const;

    /**
     * @brief Returns the width of the target zone in time
     * @return Target zone time width in frames
     */
    int getTargetZoneTimeWidth() const;

    /**
     * @brief Returns the width of the target zone in frequency
     * @return Target zone frequency width in FFT bins
     */
    int getTargetZoneFrequencyWidth() const;

    /**
     * @brief Returns the maximum number of target pairs allowed per anchor peak
     * @return Maximum number of anchor-target pairs per anchor
     */
    int getMaxPairsPerPeak() const;

    // Public for testing purposes
//private:
    /**
     * @brief Splits raw audio samples into overlapping frames
     *
     * @param audioSamples Raw time-domain audio samples
     * @return A vector of frames, where each frame is a vector of samples
     */
    std::vector<std::vector<double>> splitIntoFrames(const std::vector<double>& audioSamples) const;

    /**
     * @brief Applies a Hann window to a frame in place
     *
     * @param frame Audio frame to be windowed
     */
    void applyHannWindow(std::vector<double>& frame) const;

    /**
     * @brief Computes a hash from an anchor-target peak pair
     *
     * @param anchorFrequency Frequency bin of the anchor peak
     * @param targetFrequency Frequency bin of the target peak
     * @param deltaTime Time difference between target and anchor peaks
     * @return Hash value representing the peak pair
     */
    std::size_t computeHash(int anchorFrequency, int targetFrequency, int deltaTime) const;

    /**
     * @brief Determines whether a spectrogram point is a local maximum
     *
     * @param spectrogram Magnitude spectrogram being analyzed
     * @param centerTime Time index of the candidate point
     * @param centerFrequency Frequency-bin index of the candidate point
     * @return True if the point is a local maximum, otherwise false
     */
    bool isLocalMaximum(const std::vector<std::vector<double>>& spectrogram,
                        int centerTime,
                        int centerFrequency) const;

private:
    int frameSize; //Number of samples per FFT frame
    int hopSize; //Number of samples advanced between frames
    double peakThreshold; //Minimum magnitude required for a peak candidate

    int neighborhoodTimeRadius; //Time radius used for local maximum checks
    int neighborhoodFrequencyRadius; //Frequency radius used for local maximum checks

    int targetZoneTimeOffset;         //Time offset from anchor peak to start target pairing
    int targetZoneTimeWidth;          //Width of the target zone in time
    int targetZoneFrequencyWidth;     //Width of the target zone in frequency
    int maxPairsPerPeak;              //Maximum target pairs allowed per anchor peak
};