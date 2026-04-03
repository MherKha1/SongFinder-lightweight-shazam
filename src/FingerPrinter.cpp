/**
 * @file FingerPrinter.cpp
 * @brief Implements the FingerPrinter class for FFT-based fingerprint generation.
 * @version 2.2
 * @author Sachin Singh
 * @author Mher Khalatyan
 */

#include "FingerPrinter.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

/**
 * @brief Constructs a FingerPrinter with the given processing parameters
 *
 * Initializes all configuration values used throughout the fingerprinting
 * pipeline and validates them to ensure they fall within acceptable ranges.
 * Invalid values will cause construction to fail immediately with an exception.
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
FingerPrinter::FingerPrinter(int frameSize,
                             int hopSize,
                             double peakThreshold,
                             int neighborhoodTimeRadius,
                             int neighborhoodFrequencyRadius,
                             int targetZoneTimeOffset,
                             int targetZoneTimeWidth,
                             int targetZoneFrequencyWidth,
                             int maxPairsPerPeak)
    : frameSize(frameSize),
      hopSize(hopSize),
      peakThreshold(peakThreshold),
      neighborhoodTimeRadius(neighborhoodTimeRadius),
      neighborhoodFrequencyRadius(neighborhoodFrequencyRadius),
      targetZoneTimeOffset(targetZoneTimeOffset),
      targetZoneTimeWidth(targetZoneTimeWidth),
      targetZoneFrequencyWidth(targetZoneFrequencyWidth),
      maxPairsPerPeak(maxPairsPerPeak) {

    // Frame size must be positive so each FFT frame has a valid number of samples.
    if (this->frameSize <= 0) {
        throw std::invalid_argument("frameSize must be greater than 0.");
    }

    // Hop size must be positive so frame stepping can progress through the audio.
    if (this->hopSize <= 0) {
        throw std::invalid_argument("hopSize must be greater than 0.");
    }

    // Hop size must not exceed frame size, otherwise overlapping/adjacent framing breaks.
    if (this->hopSize > this->frameSize) {
        throw std::invalid_argument("hopSize cannot be greater than frameSize.");
    }

    // Magnitude thresholds cannot be negative because FFT magnitudes are non-negative.
    if (this->peakThreshold < 0.0) {
        throw std::invalid_argument("peakThreshold must be non-negative.");
    }

    // Neighborhood radii define search distances and must be non-negative.
    if (this->neighborhoodTimeRadius < 0 || this->neighborhoodFrequencyRadius < 0) {
        throw std::invalid_argument("Neighborhood radii must be non-negative.");
    }

    // Target peaks must occur after the anchor peak, so offset must be at least 1.
    if (this->targetZoneTimeOffset < 1) {
        throw std::invalid_argument("targetZoneTimeOffset must be at least 1.");
    }

    // The target zone must have a positive width in time.
    if (this->targetZoneTimeWidth <= 0) {
        throw std::invalid_argument("targetZoneTimeWidth must be greater than 0.");
    }

    // The target zone must have a positive width in frequency.
    if (this->targetZoneFrequencyWidth <= 0) {
        throw std::invalid_argument("targetZoneFrequencyWidth must be greater than 0.");
    }

    // Each anchor peak must be allowed to generate at least one pair.
    if (this->maxPairsPerPeak <= 0) {
        throw std::invalid_argument("maxPairsPerPeak must be greater than 0.");
    }
}

/**
 * @brief Runs the complete fingerprinting pipeline on a block of audio samples
 *
 * This function takes raw audio input, converts it into a magnitude
 * spectrogram, detects strong local peaks, and then generates fingerprint hashes
 * by pairing peaks within configured target zones.
 * 
 * @param audioSamples Raw time-domain audio samples
 * @return A vector of generated fingerprints
 */
std::vector<Fingerprint> FingerPrinter::createFingerprints(const std::vector<double>& audioSamples) const {
    // Convert the input audio into a time-frequency representation.
    std::vector<std::vector<double>> spectrogram = computeMagnitudeSpectrogram(audioSamples);

    // Detect prominent spectral peaks that will act as anchor/target candidates.
    std::vector<Peak> peaks = findPeaks(spectrogram);

    // Generate hash-based fingerprints from valid peak pairs.
    return generateHashes(peaks);
}

/**
 * @brief Computes a magnitude spectrogram from raw audio samples
 *
 * The audio is divided into overlapping frames, each frame is windowed
 * using a Hann window, transformed using FFTW, and converted into a vector of
 * magnitudes. The result is a two dimensional spectrogram indexed by time and
 * frequency.
 *
 * @param audioSamples Raw time-domain audio samples
 * @return A 2D vector representing the magnitude spectrogram
 *
 * @throws std::runtime_error If FFTW buffer allocation or FFT plan creation fails
 */
std::vector<std::vector<double>> FingerPrinter::computeMagnitudeSpectrogram(const std::vector<double>& audioSamples) const {
    // Split the input signal into overlapping analysis frames.
    std::vector<std::vector<double>> frames = splitIntoFrames(audioSamples);
    std::vector<std::vector<double>> spectrogram;

    if (frames.empty()) {
        return spectrogram;
    }

    // For a real-valued FFT, only half the spectrum plus one bin is needed.
    int fftOutputSize = (frameSize / 2) + 1;
    spectrogram.reserve(frames.size());

    // Process each frame independently.
    for (std::vector<double>& frame : frames) {
        // Apply a Hann window to reduce spectral leakage before the FFT.
        applyHannWindow(frame);

        double* input = fftw_alloc_real(frameSize);
        fftw_complex* output = fftw_alloc_complex(fftOutputSize);

        // If memory allocation fails, clean up anything that succeeded and abort.
        if (input == nullptr || output == nullptr) {
            if (input != nullptr) {
                fftw_free(input);
            }
            if (output != nullptr) {
                fftw_free(output);
            }
            throw std::runtime_error("Failed to allocate FFTW buffers.");
        }

        // Copy the windowed frame into the FFT input buffer.
        for (int index = 0; index < frameSize; ++index) {
            input[index] = frame[index];
        }

        // Create the FFT plan for real-to-complex transformation.
        fftw_plan plan = fftw_plan_dft_r2c_1d(frameSize, input, output, FFTW_ESTIMATE);
        if (plan == nullptr) {
            fftw_free(input);
            fftw_free(output);
            throw std::runtime_error("Failed to create FFTW plan.");
        }

        // Execute the FFT.
        fftw_execute(plan);

        // Convert each complex output bin into its magnitude.
        std::vector<double> magnitudes(fftOutputSize, 0.0);
        for (int bin = 0; bin < fftOutputSize; ++bin) {
            double realPart = output[bin][0];
            double imaginaryPart = output[bin][1];
            magnitudes[bin] = std::sqrt((realPart * realPart) + (imaginaryPart * imaginaryPart));
        }

        // Store this frame's magnitude spectrum in the spectrogram.
        spectrogram.push_back(magnitudes);

        // Free FFTW resources for this frame.
        fftw_destroy_plan(plan);
        fftw_free(input);
        fftw_free(output);
    }

    return spectrogram;
}

/**
 * @brief Detects strong local peaks in a spectrogram
 *
 * This function scans every time-frequency coordinate in the spectrogram,
 * discards values below the configured peak threshold, and retains only those points
 * that are strict local maxima within their surrounding neighborhood.
 * 
 * @param spectrogram Magnitude spectrogram to analyze
 * @return A vector of detected Peak objects
 */
std::vector<Peak> FingerPrinter::findPeaks(const std::vector<std::vector<double>>& spectrogram) const {
    std::vector<Peak> peaks;

    if (spectrogram.empty()) {
        return peaks;
    }

    int timeBins = static_cast<int>(spectrogram.size());
    int frequencyBins = static_cast<int>(spectrogram[0].size());

    // Examine every point in the spectrogram as a possible peak.
    for (int timeIndex = 0; timeIndex < timeBins; ++timeIndex) {
        for (int frequencyBin = 0; frequencyBin < frequencyBins; ++frequencyBin) {
            double currentMagnitude = spectrogram[timeIndex][frequencyBin];

            // Ignore points that are too weak to be meaningful peaks.
            if (currentMagnitude < peakThreshold) {
                continue;
            }

            // Keep the point only if it is the strongest within its neighborhood.
            if (isLocalMaximum(spectrogram, timeIndex, frequencyBin)) {
                peaks.emplace_back(timeIndex, frequencyBin, currentMagnitude);
            }
        }
    }

    return peaks;
}

/**
 * @brief Generates fingerprint hashes by pairing anchor peaks with target peaks
 *
 * Each peak is treated as a possible anchor. Later peaks are examined to
 * determine whether they fall inside the anchor's target zone in both time and
 * frequency. Valid anchor-target pairs are converted into hash-based fingerprints.
 * 
 * @param peaks Vector of detected spectrogram peaks
 * @return A vector of generated Fingerprint objects
 */
std::vector<Fingerprint> FingerPrinter::generateHashes(const std::vector<Peak>& peaks) const {
    std::vector<Fingerprint> fingerprints;

    if (peaks.empty()) {
        return fingerprints;
    }

    // Treat each peak as a potential anchor peak.
    for (std::size_t anchorIndex = 0; anchorIndex < peaks.size(); ++anchorIndex) {
        const Peak& anchorPeak = peaks[anchorIndex];
        int pairsCreated = 0;

        // Compute the target zone bounds relative to the current anchor.
        int minTargetTime = anchorPeak.timeIndex + targetZoneTimeOffset;
        int maxTargetTime = anchorPeak.timeIndex + targetZoneTimeOffset + targetZoneTimeWidth;
        int minTargetFrequency = anchorPeak.frequencyBin - targetZoneFrequencyWidth;
        int maxTargetFrequency = anchorPeak.frequencyBin + targetZoneFrequencyWidth;

        // Search later peaks for valid targets.
        for (std::size_t targetIndex = anchorIndex + 1; targetIndex < peaks.size(); ++targetIndex) {
            const Peak& targetPeak = peaks[targetIndex];

            if (targetPeak.timeIndex < minTargetTime) {
                continue;
            }

            // Because peaks are time-ordered, once the time exceeds the zone, no later peaks will qualify.
            if (targetPeak.timeIndex > maxTargetTime) {
                break;
            }

            // Skip targets whose frequency is outside the allowed band.
            if (targetPeak.frequencyBin < minTargetFrequency ||
                targetPeak.frequencyBin > maxTargetFrequency) {
                continue;
            }

            // Compute the time difference between anchor and target.
            int deltaTime = targetPeak.timeIndex - anchorPeak.timeIndex;

            if (deltaTime <= 0) {
                continue;
            }

            // Generate a compact hash representing the peak pair.
            std::size_t hashValue = computeHash(anchorPeak.frequencyBin,
                                                targetPeak.frequencyBin,
                                                deltaTime);

            // Store the complete fingerprint information for later matching.
            fingerprints.emplace_back(anchorPeak.timeIndex,
                                      anchorPeak.frequencyBin,
                                      targetPeak.timeIndex,
                                      targetPeak.frequencyBin,
                                      deltaTime,
                                      hashValue);

            ++pairsCreated;

            // Stop once the maximum number of allowed pairs for this anchor is reached.
            if (pairsCreated >= maxPairsPerPeak) {
                break;
            }
        }
    }

    return fingerprints;
}

/**
 * @brief Returns the configured FFT frame size
 * @return Number of samples per frame
 */
int FingerPrinter::getFrameSize() const {
    return frameSize;
}

/**
 * @brief Returns the configured hop size
 * @return Number of samples advanced between frames
 */
int FingerPrinter::getHopSize() const {
    return hopSize;
}

/**
 * @brief Returns the peak detection threshold
 * @return Minimum magnitude required for peak detection
 */
double FingerPrinter::getPeakThreshold() const {
    return peakThreshold;
}

/**
 * @brief Returns the time radius used for local maximum checks
 * @return Time neighborhood radius
 */
int FingerPrinter::getNeighborhoodTimeRadius() const {
    return neighborhoodTimeRadius;
}

/**
 * @brief Returns the frequency radius used for local maximum checks
 * @return Frequency neighborhood radius
 */
int FingerPrinter::getNeighborhoodFrequencyRadius() const {
    return neighborhoodFrequencyRadius;
}

/**
 * @brief Returns the time offset where the target zone begins
 * @return Target zone start offset in frames
 */
int FingerPrinter::getTargetZoneTimeOffset() const {
    return targetZoneTimeOffset;
}

/**
 * @brief Returns the width of the target zone in time
 * @return Target zone time width in frames
 */
int FingerPrinter::getTargetZoneTimeWidth() const {
    return targetZoneTimeWidth;
}

/**
 * @brief Returns the width of the target zone in frequency
 * @return Target zone frequency width in FFT bins
 */
int FingerPrinter::getTargetZoneFrequencyWidth() const {
    return targetZoneFrequencyWidth;
}

/**
 * @brief Returns the maximum number of target pairs allowed per anchor peak
 * @return Maximum number of anchor-target pairs per anchor
 */
int FingerPrinter::getMaxPairsPerPeak() const {
    return maxPairsPerPeak;
}

/**
 * @brief Splits raw audio samples into overlapping frames
 *
 * The audio signal is divided into fixed-size frames using the configured
 * hop size. Each frame contains frameSize samples and is suitable for subsequent FFT
 * analysis.
 * 
 * @param audioSamples Raw time-domain audio samples
 * @return A vector of frames, where each frame is a vector of samples
 */
std::vector<std::vector<double>> FingerPrinter::splitIntoFrames(const std::vector<double>& audioSamples) const {
    std::vector<std::vector<double>> frames;

    if (audioSamples.size() < static_cast<std::size_t>(frameSize)) {
        return frames;
    }

    // Move through the audio signal one hop at a time, extracting complete frames.
    for (std::size_t startIndex = 0;
         startIndex + static_cast<std::size_t>(frameSize) <= audioSamples.size();
         startIndex += static_cast<std::size_t>(hopSize)) {
        std::vector<double> frame(frameSize);

        // Copy the samples that belong to the current frame.
        for (int i = 0; i < frameSize; ++i) {
            frame[i] = audioSamples[startIndex + static_cast<std::size_t>(i)];
        }

        frames.push_back(frame);
    }

    return frames;
}

/**
 * @brief Applies a Hann window to a frame in place
 * 
 * This reduces edge discontinuities before FFT processing and helps reduce
 * spectral leakage in the resulting frequency-domain representation.
 *
 * @param frame Audio frame to be windowed
 */
void FingerPrinter::applyHannWindow(std::vector<double>& frame) const {
    int frameLength = static_cast<int>(frame.size());

    if (frameLength <= 1) {
        return;
    }

    constexpr double pi = 3.14159265358979323846;

    // Multiply each sample by its Hann window coefficient.
    for (int index = 0; index < frameLength; ++index) {
        double multiplier = 0.5 * (1.0 - std::cos((2.0 * pi * index) / (frameLength - 1)));
        frame[index] *= multiplier;
    }
}

/**
 * @brief Computes a hash from an anchor-target peak pair
 * 
 * Packs the anchor frequency, target frequency, and delta time into a single
 * integer value that can be used for efficient fingerprint storage and comparison.
 *
 * @param anchorFrequency Frequency bin of the anchor peak
 * @param targetFrequency Frequency bin of the target peak
 * @param deltaTime Time difference between target and anchor peaks
 * @return Hash value representing the peak pair
 */
std::size_t FingerPrinter::computeHash(int anchorFrequency, int targetFrequency, int deltaTime) const {
    return (static_cast<std::size_t>(anchorFrequency) << 32) |
           (static_cast<std::size_t>(targetFrequency) << 16) |
           static_cast<std::size_t>(deltaTime);
}

/**
 * @brief Determines whether a spectrogram point is a local maximum
 * 
 * Examines all neighboring points within the configured time and frequency
 * radii and returns true only if the candidate point is strictly greater than all
 * other points in that neighborhood.
 *
 * @param spectrogram Magnitude spectrogram being analyzed
 * @param centerTime Time index of the candidate point
 * @param centerFrequency Frequency-bin index of the candidate point
 * @return True if the point is a local maximum, otherwise false
 */
bool FingerPrinter::isLocalMaximum(const std::vector<std::vector<double>>& spectrogram,
                                   int centerTime,
                                   int centerFrequency) const {
    double centerValue = spectrogram[centerTime][centerFrequency];

    int timeBins = static_cast<int>(spectrogram.size());
    int frequencyBins = static_cast<int>(spectrogram[0].size());

    // Compute the neighborhood bounds while staying within array limits.
    int startTime = std::max(0, centerTime - neighborhoodTimeRadius);
    int endTime = std::min(timeBins - 1, centerTime + neighborhoodTimeRadius);
    int startFrequency = std::max(0, centerFrequency - neighborhoodFrequencyRadius);
    int endFrequency = std::min(frequencyBins - 1, centerFrequency + neighborhoodFrequencyRadius);

    // Compare the candidate against every other point in its neighborhood.
    for (int timeIndex = startTime; timeIndex <= endTime; ++timeIndex) {
        for (int frequencyBin = startFrequency; frequencyBin <= endFrequency; ++frequencyBin) {
            if (timeIndex == centerTime && frequencyBin == centerFrequency) {
                continue;
            }

            if (spectrogram[timeIndex][frequencyBin] >= centerValue) {
                return false;
            }
        }
    }

    return true;
}
