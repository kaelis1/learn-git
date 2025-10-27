#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <algorithm>

int main() {

    cv::VideoCapture cap("TrafficLight.mp4");
    if (!cap.isOpened()) {
        std::cout << "错误：无法打开视频文件！" << std::endl;
        return -1;
    }

    int width = (int)cap.get(cv::CAP_PROP_FRAME_WIDTH);
    int height = (int)cap.get(cv::CAP_PROP_FRAME_HEIGHT);
    double fps = cap.get(cv::CAP_PROP_FPS);

    cv::VideoWriter writer("result.avi", 
                          cv::VideoWriter::fourcc('M','J','P','G'), 
                          fps, 
                          cv::Size(width, height));

    cv::Mat frame, hsv;

    while (cap.read(frame)) {
        if (frame.empty()) break;

        cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);
        
        std::string color_text = "None";

        cv::Mat red_mask1, red_mask2, red_mask;
        cv::Mat green_mask;
        
        cv::inRange(hsv, cv::Scalar(0, 145, 100), cv::Scalar(3, 155, 255), red_mask1);
        cv::inRange(hsv, cv::Scalar(170, 145, 100), cv::Scalar(180, 155, 255), red_mask2);
        red_mask = red_mask1 | red_mask2;
        

        cv::inRange(hsv, cv::Scalar(30, 210, 90), cv::Scalar(92, 255, 193), green_mask);
        
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(7, 7));
        cv::morphologyEx(red_mask, red_mask, cv::MORPH_CLOSE, kernel);
        cv::morphologyEx(green_mask, green_mask, cv::MORPH_CLOSE, kernel);
        
        std::vector<std::vector<cv::Point>> contours;
        cv::Scalar box_color(255, 255, 255);
        
        cv::findContours(red_mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
        if (!contours.empty()) {
            auto largest = *std::max_element(contours.begin(), contours.end(),
                [](const auto& a, const auto& b) {
                    return cv::contourArea(a) < cv::contourArea(b);
                });
            if (cv::contourArea(largest) > 500) {
                cv::rectangle(frame, cv::boundingRect(largest), cv::Scalar(0, 0, 255), 2);
                color_text = "Red";
                box_color = cv::Scalar(0, 0, 255);
            }
        }

        if (color_text == "None") {
            cv::findContours(green_mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
            if (!contours.empty()) {
                auto largest = *std::max_element(contours.begin(), contours.end(),
                    [](const auto& a, const auto& b) {
                        return cv::contourArea(a) < cv::contourArea(b);
                    });
                if (cv::contourArea(largest) > 500) {
                    cv::rectangle(frame, cv::boundingRect(largest), cv::Scalar(0, 255, 0), 2);
                    color_text = "Green";
                    box_color = cv::Scalar(0, 255, 0);
                }
            }
        }

        cv::putText(frame, color_text, 
                   cv::Point(20, 40), 
                   cv::FONT_HERSHEY_SIMPLEX, 
                   1.0, cv::Scalar(255, 255, 255), 2);  
        
        writer.write(frame);
        
        cv::imshow("Traffic Light Detection", frame);
        if (cv::waitKey(1) == 'q') break;
    }
    return 0;
}