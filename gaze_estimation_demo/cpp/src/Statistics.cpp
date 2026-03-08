#include "Statistics.hpp"

#include <opencv2/opencv.hpp>

void Statistics::increment(uint32_t i, uint32_t j)
{
    slotCounts[i * cols + j]++;
    totalCounts++;
}

float Statistics::fraction(uint32_t i, uint32_t j)
{
    if (totalCounts == 0) return 0.0f;
    return static_cast<float>(slotCounts[i * cols + j]) / totalCounts;
}


void Statistics::showHeatMap(const std::string& windowName)
{
    if (totalCounts == 0) return;

    // 1. 建立一個小型的矩陣 (rows x cols) 存放每個格子的次數
    cv::Mat grid(rows, cols, CV_32FC1);
    for (uint32_t i = 0; i < rows; ++i) {
        for (uint32_t j = 0; j < cols; ++j) {
            grid.at<float>(i, j) = fraction(i, j);
        }
    }

    // 2. 正規化到 0-255，方便顯示
    cv::Mat normalized;
    cv::normalize(grid, normalized, 0, 255, cv::NORM_MINMAX, CV_8UC1);

    int baseSize = 200;
    cv::Mat display;
    cv::resize(normalized, display, cv::Size(baseSize * cols, baseSize * rows), 0, 0, cv::INTER_NEAREST);

    // 4. 計算格子大小並繪製文字與邊框
    int cellW = baseSize;
    int cellH = baseSize;

    // 4. 套用熱力圖顏色 (COLORMAP_JET: 藍色代表低，紅色代表高)
    cv::Mat heatmap;
    cv::applyColorMap(display, heatmap, cv::COLORMAP_JET);

    for (uint32_t i = 0; i < rows; ++i) {
        for (uint32_t j = 0; j < cols; ++j) {
            // 計算目前格子的百分比文字
            float p = fraction(i, j) * 100.0f;
            std::stringstream ss;
            ss << std::fixed << std::setprecision(1) << p << "%";
            std::string text = ss.str();

            // 計算文字擺放位置 (格子中心)
            // OpenCV 文字坐標是左下角，所以要做一點偏移
            int textX = j * cellW + cellW / 4; 
            int textY = i * cellH + cellH / 2 + 10;

            // 畫上黑色外框文字 (讓它在不同背景顏色下都清楚)
            cv::putText(heatmap, text, cv::Point(textX + 1, textY + 1), 
                        cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 0, 0), 2);
            // 畫上白色主要文字
            cv::putText(heatmap, text, cv::Point(textX, textY), 
                        cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(255, 255, 255), 2);
            
            // 順便畫上格子邊框
            cv::rectangle(heatmap, cv::Rect(j * cellW, i * cellH, cellW, cellH), 
                          cv::Scalar(255, 255, 255), 1);
        }
    }

    cv::imshow(windowName, heatmap);
}