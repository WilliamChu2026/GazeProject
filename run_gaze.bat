@echo off
setlocal enabledelayedexpansion

set "PROJ_DIR=%~dp0"

cd /d "%PROJ_DIR%build\intel64\Release"

call "D:\Intel\openvino\setupvars.bat"

:: --- Model Path ---
set "MODEL_DIR=%PROJ_DIR%models"
set "GAZE_M=%MODEL_DIR%\intel\gaze-estimation-adas-0002\FP16\gaze-estimation-adas-0002.xml"
set "FD_M=%MODEL_DIR%\intel\face-detection-retail-0005\FP16\face-detection-retail-0005.xml"
set "HP_M=%MODEL_DIR%\intel\head-pose-estimation-adas-0001\FP16\head-pose-estimation-adas-0001.xml"
set "LM_M=%MODEL_DIR%\intel\facial-landmarks-35-adas-0002\FP16\facial-landmarks-35-adas-0002.xml"
set "ES_M=%MODEL_DIR%\public\open-closed-eye-0001\FP16\open-closed-eye-0001.xml"
set "OD_M=%MODEL_DIR%\public\yolo26n_openvino_model\FP32\yolo26n.xml"

:: --- Execution Parameters ---
set "INPUT_SRC=4"
set "DEVICE=CPU"

echo Starting Gaze Estimation Demo with Input: %INPUT_SRC% ...

:: --- Execute ---
gaze_estimation_demo.exe ^
    -d "%DEVICE%" ^
    -i "%INPUT_SRC%" ^
    -m "%GAZE_M%" ^
    -m_fd "%FD_M%" ^
    -m_hp "%HP_M%" ^
    -m_lm "%LM_M%" ^
    -m_es "%ES_M%" ^
    -m_od "%OD_M%"


endlocal



    

