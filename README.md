# Eye-Tracking Retail Decision Analysis System

## 1. Abstract
This project is an advanced, real-time Retail Decision Analysis System designed to understand the "WHY" behind customer purchase behaviors. By utilizing a dual-camera setup (Intel RealSense for facial/gaze tracking and a standard webcam for shelf/hand tracking), the system captures multi-dimensional shopper interactions. 

Powered by **OpenVINO**, the core AI engine runs a highly optimized, multi-stage inference pipeline. 

## 2. Dependencies
The project relies on the following core libraries for vision, AI inference, and hardware communication:
* **OpenCV** (Image processing and visualization)
* **OpenVINO Toolkit** (High-performance AI inference)
* **Intel RealSense SDK 2.0 (`librealsense`)** (Depth and RGB streaming)
* **SQLite3** (Local data persistence)

> **Note:** These dependencies are configured to be located and linked **automatically via CMake** during the build process. Ensure you have the base SDKs installed on your system environment before building.

### Auto-Fetched Dependencies (No action required)
The following libraries are automatically downloaded, compiled, and linked into the project via CMake's `FetchContent` during the build process. You do **not** need to install them manually:
* **GLFW3** (Window management and OpenGL context)
* **GLM** (Mathematics library for 3D software)
* **YAML-CPP** (Configuration parsing)

## 3. Build Instructions
This project uses CMake for cross-platform build generation. Follow these steps to build the project from the root repository:

```bash
# Create a build directory and navigate into it
mkdir build && cd build

# Generate the build files
cmake ../

# Compile the project (Linux/macOS)
make -j$(nproc)
# Or for Windows (using MSVC)
cmake --build . --config Release
```

## 4. How to Run
We have provided convenient execution scripts at the root of the repository to launch the system with all necessary model paths and camera configurations loaded automatically.

For Windows:
Open your Command Prompt or PowerShell at the root repository and execute:
```bash
run_gaze.bat
```
For Linux:
Open your terminal at the root repository, ensure the script has execution permissions, and run:
```bash
chmod +x run_gaze.sh
./run_gaze.sh
```

## 5. Demo Reels
https://drive.google.com/file/d/1AggPqxxgztnnxUeeMg46IGe6qAB0pWqh/view?usp=drive_link