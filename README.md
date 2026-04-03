# Lightweight Shazam

## Overview
This project is an audio fingerprinting system that identifies songs from microphone input, similar to Shazam.(CS 3307 Project)

## Features
- Real-time audio recording using PortAudio
- FFT-based signal processing (FFTW3)
- Acoustic fingerprint generation using peak detection
- SQLite database for storing and matching fingerprints
- GUI built with wxWidgets

## Tech Stack
- C++
- FFTW3
- SQLite
- PortAudio
- wxWidgets

Build Instructions:

macOS / Linux:
- Use the provided Makefile

Windows:
- Use the provided CMake configuration (see Windows section below)

### **IMPORTANT NOTE**
If song matching isn't working with a song that you know to be in the database, either play the song closer to the microphone on your laptop or use an external microphone as your laptop's hardware may be enhancing the audio and removing important parts.

We recommend that you use 10s+ samples when trying to match with the database for the most consistent results.

## Windows Setup

### 1. Install Required Tools

- Install Visual Studio (with "Desktop development with C++")
- Install CMake: 
```bash 
https://cmake.org/download/
```   
(Make sure to select "Add CMake to PATH" during installation)

- Install vcpkg: 
```bash
https://github.com/microsoft/vcpkg
```

---

### 2. Install Dependencies
```bash
C:\vcpkg\vcpkg.exe install fftw3 sqlite3 portaudio wxwidgets --triplet x64-windows
```
---

### 3. Build the Project
```bash
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
```
```bash
cmake --build build --config Debug
```
---

### 4. Run the Application
```bash
.\build\Debug\lightweight_shazam.exe
```
---

### Notes
- If cmake is not recognized, restart your terminal after installation

## MacOS Setup

### 1. Install Required Tools
- Install Xcode Command Line Tools: 
```bash 
xcode-select --install
```
- Install HomeBrew: 
```bash 
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)" 
```

### 2. Install Dependencies
```bash
brew install fftw3 sqlite3 portaudio wxwidgets pkg-config
```

### 3. Build the Project
- Build the project from the root using: 
```bash
make
```
This builds an executable called lightweight_shazam

### 4. Run the Project
- In order to run the project, simple use the command: 
```bash
./lightweight_shazam
```

### MacOS Notes
 - If no microphone appears in the dropdown:
    - Go to System Settings -> Privacy and Security -> Microphone -> Enable access for Terminal
    - This should fix the issue as the code didn't have access to your microphone.
