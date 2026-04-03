#include <iostream>
#include <string>
#include "MicrophoneRecorder.h"

int main() {
    MicrophoneRecorder recorder;

    if (!recorder.initialize()) {
        std::cerr << "Initialization failed: " << recorder.getLastError() << "\n";
        return 1;
    }

    if (!recorder.microphoneAvailable()) {
        std::cerr << "No microphone found.\n";
        return 1;
    }

    std::cout << "Microphone detected: " << recorder.getSelectedMicrophoneName() << "\n";
    std::cout << "Press Enter to start recording...";
    std::cin.get();

    if (!recorder.startRecording()) {
        std::cerr << "Failed to start recording: " << recorder.getLastError() << "\n";
        return 1;
    }

    std::cout << "Recording... Press Enter to stop.";
    std::cin.get();

    recorder.stopRecording();

    std::cout << "Captured samples: " << recorder.getBuffer().size() << "\n";
    return 0;
}