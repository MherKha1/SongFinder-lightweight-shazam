/**
 * @file Peak.h
 * @brief Defines the Peak structure used to represent detected spectrogram peaks
 */

#pragma once

/**
 * @struct Peak
 * @brief Represents a strong local peak in a spectrogram
 *
 * A Peak stores the time position, frequency-bin position, and magnitude
 * of a detected spectrogram point that passed the peak-selection process.
 */
struct Peak {
    int timeIndex; //Time-frame index where the peak occurs
    int frequencyBin; //Frequency-bin index where the peak occurs
    double magnitude; //Magnitude of the peak at this time-frequency point

    /**
     * @brief Constructs a default Peak
     *
     * Initializes all values to zero
     */
    Peak() : timeIndex(0), frequencyBin(0), magnitude(0.0) {}

    /**
     * @brief Constructs a Peak with explicit values
     *
     * @param timeIndex Time-frame index where the peak occurs
     * @param frequencyBin Frequency-bin index where the peak occurs
     * @param magnitude Magnitude of the peak
     */
    Peak(int timeIndex, int frequencyBin, double magnitude)
        : timeIndex(timeIndex), frequencyBin(frequencyBin), magnitude(magnitude) {}
};