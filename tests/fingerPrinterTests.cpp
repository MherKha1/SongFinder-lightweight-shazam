/**
 * This file will be used as the testing file for the FingerPrinter class and will test all acceptance tests as outlined in
 * the project proposal document
*/
#include "FingerPrinter.h"

#include <cmath>
#include <iostream>
#include <vector>
#include <random>
#include <unordered_set>

//Defining constants used to generate and test samples
const double PI = 3.14159265358979323846;
const int sampleRate = 8000;
const double durationSeconds = 1.0;

const double freqA = 440.0;
const double freqB = 880.0;

const double noiseAmplitude = 0.05;
const double similarityThreshold = 0.50;
const double noiseDominanceThreshold = 0.20;


//Generate a sine wave to be used for testing
std::vector<double> generateSineWave(double frequency) {
    int samples = durationSeconds * sampleRate;
    std::vector<double> signal(samples);

    for (int i = 0; i < samples; i++) {
        double t = (double)i / sampleRate;
        signal[i] = sin(2 * PI * frequency * t);
    }

    return signal;
}

//Generate a two tone signal to be used for US3 tests
std::vector<double> generateTwoToneSignal() {

    std::vector<double> a = generateSineWave(freqA);
    std::vector<double> b = generateSineWave(freqB);

    std::vector<double> signal(a.size());

    for (size_t i = 0; i < signal.size(); i++) {
        signal[i] = a[i] + 0.8 * b[i];
    }

    return signal;
}


//Adds noise to a signal to ensure real life background noise doesn't affect outcomes
std::vector<double> addNoise(const std::vector<double>& signal) {

    std::vector<double> noisy = signal;

    std::mt19937 gen(12345);
    std::uniform_real_distribution<double> dist(-noiseAmplitude, noiseAmplitude);

    for (double& s : noisy) {
        s += dist(gen);
    }

    return noisy;
}


//Generates white noise to be used as a control for noise testing
std::vector<double> generateWhiteNoise() {

    int samples = durationSeconds * sampleRate;
    std::vector<double> noise(samples);

    std::mt19937 gen(54321);
    std::uniform_real_distribution<double> dist(-1.0, 1.0);

    for (double& s : noise) {
        s = dist(gen);
    }

    return noise;
}


//Method that will be used to compare the similarity of hash values between two fingerprints to check for similarity between samples
double hashSimilarity(const std::vector<Fingerprint>& a,
                      const std::vector<Fingerprint>& b) {

    if (a.empty() || b.empty()) return 0.0;

    std::unordered_set<size_t> hashes;

    for (auto& f : a) {
        hashes.insert(f.hashValue);
    }

    int shared = 0;

    for (auto& f : b) {
        if (hashes.count(f.hashValue)) shared++;
    }

    int smaller = std::min(a.size(), b.size());

    return (double)shared / smaller;
}


//Helper method that will be used to simply print out test results
void printResult(std::string name, bool pass, int &passed, int &failed) {

    if (pass) {
        std::cout << "[PASS] " << name << std::endl;
        passed++;
    } else {
        std::cout << "[FAIL] " << name << std::endl;
        failed++;
    }
}



int main() {

    FingerPrinter fp(
        1024,
        512,
        15.0,
        2,
        3,
        1,
        8,
        20,
        5
    );

    int passed = 0;
    int failed = 0;


    //US2 - Acceptance Tests:

    std::vector<double> signal = generateSineWave(freqA);
    auto spectrogram = fp.computeMagnitudeSpectrogram(signal);

    //Ensure valid input is accepted
    printResult("US2 - Input time-domain signal accepted", !spectrogram.empty(), passed, failed);


    //Ensure FFT is being applied correctly
    bool fftCorrect = false;

    if (!spectrogram.empty()) {

        int peakBin = 0;

        for (size_t i = 1; i < spectrogram[0].size(); i++) {
            if (spectrogram[0][i] > spectrogram[0][peakBin])
                peakBin = i;
        }

        double expected =
            freqA * fp.getFrameSize() / sampleRate;

        fftCorrect = std::abs(peakBin - expected) <= 1;
    }

    printResult("US2 - FFT applied", fftCorrect, passed, failed);


    //Test to make sure the spectrogram was produced
    printResult("US2 - Frequency spectrum produced", !spectrogram.empty() && !spectrogram[0].empty(), passed, failed);


    //Test to ensure FFT produces the expected FFT dimensions
    bool correctSize = false;

    if (!spectrogram.empty()) {

        int expectedCols = fp.getFrameSize()/2 + 1;

        correctSize = spectrogram[0].size() == expectedCols;
    }

    printResult("US2 - FFT dimensions correct", correctSize, passed, failed);



    //US3 - Acceptance Tests:

    std::vector<double> twoTone = generateTwoToneSignal();
    auto spectro = fp.computeMagnitudeSpectrogram(twoTone);

    std::vector<Peak> peaks = fp.findPeaks(spectro);


    //Ensure peaks are properly detected
    printResult("US3 - Peaks above threshold detected", !peaks.empty(), passed, failed);


    //Test to ensure similar/exact sounds produce similar/exact hashes
    auto f1 = fp.createFingerprints(twoTone);
    auto f2 = fp.createFingerprints(twoTone);

    bool consistent = (f1.size() == f2.size());

    if (consistent) {

        for (size_t i = 0; i < f1.size(); i++) {
            if (f1[i].hashValue != f2[i].hashValue) {
                consistent = false;
                break;
            }
        }
    }

    printResult("US3 - Hashes generated consistently", consistent, passed, failed);


    //Test to ensure that similar songs/samples produce similar fingerprints
    auto noisy = addNoise(twoTone);

    auto cleanHashes = fp.createFingerprints(twoTone);
    auto noisyHashes = fp.createFingerprints(noisy);

    double similarity = hashSimilarity(cleanHashes, noisyHashes);

    printResult("US3 - Same song produces similar fingerprints", similarity >= similarityThreshold, passed, failed);


    //Test to ensure white noise does not produce fingerprints similar to a real audio sample
    auto whiteNoise = generateWhiteNoise();
    auto noiseHashes = fp.createFingerprints(whiteNoise);

    double noiseSimilarity = hashSimilarity(cleanHashes, noiseHashes);

    printResult("US3 - Noise does not dominate hash generation", noiseSimilarity <= noiseDominanceThreshold, passed, failed);

    std::cout << "\nPassed: " << passed << std::endl;
    std::cout << "Failed: " << failed << std::endl;

    return failed == 0 ? 0 : 1;
}