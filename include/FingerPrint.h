/**
 * @file FingerPrint.h
 * @brief Defines the Fingerprint structure used to store generated hash data
 * 
 * @author Sachin Singh
 * @author Mher Khalatyan
 */

#pragma once

#include <cstddef>

/**
 * @struct Fingerprint
 * @brief Represents one generated fingerprint from an anchor-target peak pair
 *
 * A Fingerprint stores the anchor peak location, target peak location,
 * the time difference between them, and the hash value computed from
 * that relationship.
 */
struct Fingerprint {
    int anchorTime; //Time-frame index of the anchor peak
    int anchorFrequency; //Frequency-bin index of the anchor peak
    int targetTime; //Time-frame index of the target peak
    int targetFrequency; //Frequency-bin index of the target peak
    int deltaTime; //Time difference between target and anchor peaks
    std::size_t hashValue; //Hash generated from the anchor-target relationship

    /**
     * @brief Constructs a default Fingerprint
     *
     * Initializes all values to zero
     */
    Fingerprint()
        : anchorTime(0),
          anchorFrequency(0),
          targetTime(0),
          targetFrequency(0),
          deltaTime(0),
          hashValue(0) {
    }

    /**
     * @brief Constructs a Fingerprint with explicit values
     *
     * @param anchorTime Time-frame index of the anchor peak
     * @param anchorFrequency Frequency-bin index of the anchor peak
     * @param targetTime Time-frame index of the target peak
     * @param targetFrequency Frequency-bin index of the target peak
     * @param deltaTime Time difference between target and anchor peaks
     * @param hashValue Final hash value for this fingerprint
     */
    Fingerprint(int anchorTime,
                int anchorFrequency,
                int targetTime,
                int targetFrequency,
                int deltaTime,
                std::size_t hashValue)
        : anchorTime(anchorTime),
          anchorFrequency(anchorFrequency),
          targetTime(targetTime),
          targetFrequency(targetFrequency),
          deltaTime(deltaTime),
          hashValue(hashValue) {
    }
};