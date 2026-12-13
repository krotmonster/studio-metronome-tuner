# Studio Metronome & Tuner (iOS 16+ & Android 8+)

A cross-platform **Studio Dark** metronome with microphone-based Auto-BPM detection and a YIN chromatic/guitar tuner, powered by a shared real-time **C++17 DSP core**.

## Architecture

- **`dsp/` (Shared C++17 DSP Engine — zero external dependencies):**
  - `MetronomeEngine` (`metronome_engine.hpp/.cpp`) — lock-free sample-accurate metronome with built-in Accent / Normal / Subdivision click synthesis and zero allocations in the audio render callback.
  - `YinPitchDetector` (`yin_pitch_detector.hpp/.cpp`) — YIN pitch detector (40–1400 Hz) with RMS noise gate, parabolic interpolation, harmonic/octave resilience, and `A4` calibration (`432 / 440 / 442 Hz`).
  - `AutoBpmDetector` (`auto_bpm_detector.hpp/.cpp`) — onset flux + autocorrelation tempo estimator (45–220 BPM) with live 18-bar waveform telemetry.
  - `dsp_bridge.h/.cpp` — pure C ABI bridge shared by Swift (iOS) and JNI (Android).
- **`ios/StudioMetronome/` (SwiftUI + `AVAudioEngine` + `CoreHaptics`):**
  - `AudioEngineManager.swift`, `HapticsManager.swift`, `AppViewModel.swift`, and Studio Dark views (`RootView`, `MetronomeView`, `AutoBpmDrawerView`, `TunerView`).
- **`android/` (Kotlin + Jetpack Compose + NDK/JNI):**
  - `app/src/main/cpp/` (`CMakeLists.txt`, `jni_bridge.cpp`) — compiles `dsp/` into `libstudio_dsp_jni.so` (`arm64-v8a`, `armeabi-v7a`, `x86_64`).
  - `audio/` (`DspNative.kt`, `AndroidAudioEngine.kt`, `AndroidHapticsManager.kt`) — low-latency `AudioTrack` + `AudioRecord` (`UNPROCESSED`/`MIC`) + `Vibrator`.
  - `ui/` (`RootScreen.kt`, `MetronomeScreen.kt`, `AutoBpmDrawer.kt`, `TunerScreen.kt`) — Jetpack Compose Studio Dark UI.
- **`project.yml`** — XcodeGen specification for iOS 16.0+.

---

## Automated Cloud Builds (GitHub Actions)

Every push to `main` / `master` (or manual workflow dispatch) runs C++17 DSP unit tests and builds both mobile apps automatically:

1. **iOS (`.ipa` without a Mac):** [.github/workflows/ios-build.yml](.github/workflows/ios-build.yml) runs on `macos-15`, executes `./dsp/run_tests.sh`, generates the Xcode project with XcodeGen, builds an unsigned Release `.app`, and uploads **`StudioMetronome-unsigned-ipa`** (`StudioMetronome-unsigned.ipa`).
   - Install on iPhone 12+ from Windows using **[Sideloadly](https://sideloadly.io/)** or **AltStore** with your Apple ID, then trust your developer profile and enable **Developer Mode** in iOS Settings.
2. **Android (`.apk`):** [.github/workflows/android-build.yml](.github/workflows/android-build.yml) runs on `ubuntu-latest`, executes `./dsp/run_tests.sh`, compiles the NDK/JNI + Jetpack Compose app, and uploads **`StudioMetronome-android-apk`** (`app-debug.apk`).

---

## Running C++ DSP Unit Tests Locally

### Windows
If no C++ compiler is installed yet, install LLVM/Clang:
```powershell
winget install LLVM.LLVM
```
Reopen PowerShell and run:
```powershell
.\dsp\run_tests.ps1
```

### macOS / Linux
```bash
chmod +x dsp/run_tests.sh
./dsp/run_tests.sh
```
Or with CMake:
```bash
cmake -S dsp -B dsp/build
cmake --build dsp/build
ctest --test-dir dsp/build --output-on-failure
```

---

## Local Mobile Builds

### iOS (macOS + Xcode)
```bash
brew install xcodegen
xcodegen generate
open StudioMetronome.xcodeproj
```
Select your Signing Team in Xcode and run on a physical iPhone 12+ (CoreHaptics and live microphone routing require hardware).

### Android (Android Studio)
1. Open `studio-metronome-tuner/android` in **Android Studio**.
2. Ensure **NDK (`27.0.12077973`)** and **CMake (`3.22.1`)** are installed in **SDK Manager → SDK Tools**.
3. Sync Gradle and run on an Android 8.0+ device.
