#!/bin/bash

# --- 環境變數設定 ---
# 停用 GStreamer 以確保 OpenCV 優先使用 V4L2 捕捉 RealSense 或 USB Cam
#export OPENCV_VIDEOIO_PRIORITY_GSTREAMER=0

PROJ_DIR=$(cd "$(dirname "$0")" && pwd)

cd "${PROJ_DIR}/build/intel64/Release"

# --- 模型路徑設定 (建議使用相對路徑或絕對路徑) ---
MODEL_DIR="${PROJ_DIR}/models"
GAZE_M="${MODEL_DIR}/intel/gaze-estimation-adas-0002/FP16/gaze-estimation-adas-0002.xml"
FD_M="${MODEL_DIR}/intel/face-detection-retail-0005/FP16/face-detection-retail-0005.xml"
HP_M="${MODEL_DIR}/intel/head-pose-estimation-adas-0001/FP16/head-pose-estimation-adas-0001.xml"
LM_M="${MODEL_DIR}/intel/facial-landmarks-35-adas-0002/FP16/facial-landmarks-35-adas-0002.xml"
ES_M="${MODEL_DIR}/public/open-closed-eye-0001/FP16/open-closed-eye-0001.xml"
OD_M="${MODEL_DIR}/public/yolo26n_openvino_model/TEST/yolo26n.xml"

# --- 執行參數 ---
INPUT_SRC="4" # 攝影機 Index
DEVICE="CPU"  # 可以改成 GPU (如有 iGPU) 或 MYRIAD

echo "Starting Gaze Estimation Demo with Input: $INPUT_SRC ..."

.gaze_estimation_demo \
    -d "$DEVICE" \
    -i "$INPUT_SRC" \
    -m "$GAZE_M" \
    -m_fd "$FD_M" \
    -m_hp "$HP_M" \
    -m_lm "$LM_M" \
    -m_es "$ES_M" \
    -m_od "$OD_M" \

    # 如果要存檔，可以取消下面這行的註釋
    # -o ~/Downloads/output_gaze.avi
