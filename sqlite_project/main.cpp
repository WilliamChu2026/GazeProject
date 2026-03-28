#include "sqlite3.h"
#include <opencv2/opencv.hpp>

#include "iostream"

int main()
{
    /*
    int rc;
    sqlite3* db = NULL;

    rc = sqlite3_open("tutorial.db", &db);
    if (rc != SQLITE_OK) {
        printf("sqlite3_open failed, %s\n", sqlite3_errmsg(db));
        return 1; // EXIT_FAILURE
    }

    rc = sqlite3_close(db);
    if (rc != SQLITE_OK) {
        printf("sqlite3_close failed, %s\n", sqlite3_errmsg(db));
        return 1; // EXIT_FAILURE
    }
    */

    /* * 1. Initialize VideoCapture.
     * 0 is usually the default camera.
     * Use cv::CAP_DSHOW on Windows for better Logitech support.
     */
    cv::VideoCapture cap(0, cv::CAP_DSHOW);
    //cv::VideoCapture cap(0);

    // 2. Check if the camera opened successfully
    if (!cap.isOpened()) {
        std::cerr << "Error: Could not open the camera!" << std::endl;
        return -1;
    }

    cap.set(cv::CAP_PROP_FRAME_WIDTH , 1280);
    cap.set(cv::CAP_PROP_FRAME_HEIGHT,  720);

    cap.set(cv::CAP_PROP_FOURCC, cv::VideoWriter::fourcc('M', 'J', 'P', 'G'));

    cv::Mat frame;
    std::cout << "Streaming started. Press 'q' to exit..." << std::endl;

    while (true) {
        // 3. Grab a new frame from the camera buffer
        //cap >> frame;
        cap.read(frame);

        // 4. Check if the frame is valid
        if (frame.empty()) {
            std::cerr << "Error: Blank frame grabbed!" << std::endl;
            break;
        }

        // 5. Display the frame in a window
        cv::imshow("Logi Webcam Stream", frame);

        /* * 6. Wait for 1ms for a key press.
         * If 'q' is pressed, break the loop.
         */
        if (cv::waitKey(1) == 'q') {
            break;
        }

    }

    // 7. Release resources and close all windows
    cap.release();
    cv::destroyAllWindows();

    //db = NULL;
    return 0;
}


