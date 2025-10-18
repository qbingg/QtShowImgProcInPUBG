#ifndef IMGPROCTHREAD_H
#define IMGPROCTHREAD_H

#include"ScreenCapture.h"
#include <opencv2/opencv.hpp>
#include<QThread>
#include <QImage>
#include<QDebug>

class ImgProcThread:public QThread
{
    Q_OBJECT
private:
    //截图区域
    int x1;
    int y1;
    int x2;
    int y2;

    int comboboxShowImgIndex;

    // 将cv::Mat转换为QImage
    static QImage cvMatToQImage(const cv::Mat& mat) {
        switch(mat.type()) {
        case CV_8UC1: { // 灰度图 → 转换为RGB
            // 方法1: 使用OpenCV转换
            cv::Mat rgb;
            cv::cvtColor(mat, rgb, cv::COLOR_GRAY2RGB);
            return QImage(rgb.data, rgb.cols, rgb.rows,
                          static_cast<int>(rgb.step), QImage::Format_RGB888).copy();
        }
        case CV_8UC3: { // BGR彩色图
            QImage image(mat.data, mat.cols, mat.rows,
                         static_cast<int>(mat.step), QImage::Format_BGR888);
            return image.copy();
        }
        case CV_8UC4: { // BGRA彩色图 - 修正版本
            // 重要：需要将BGRA转换为RGBA，背景仍透明，但是色彩通道错乱
            cv::Mat rgba;
            cv::cvtColor(mat, rgba, cv::COLOR_BGRA2RGBA);
            return QImage(rgba.data, rgba.cols, rgba.rows,
                          static_cast<int>(rgba.step), QImage::Format_RGBA8888).copy();
        }
        case CV_32FC1: { // 单通道浮点图（如sqrBoxFilter结果）
            // 归一化到0-255并转换为8UC1
            cv::Mat normalized;
            cv::normalize(mat, normalized, 0, 255, cv::NORM_MINMAX, CV_8UC1);
            // 再转换为RGB显示
            cv::Mat rgb;
            cv::cvtColor(normalized, rgb, cv::COLOR_GRAY2RGB);
            return QImage(rgb.data, rgb.cols, rgb.rows,
                          static_cast<int>(rgb.step), QImage::Format_RGB888).copy();
        }
        case CV_32FC3: { // 三通道浮点图
            // 归一化到0-255并转换为8UC3
            cv::Mat normalized;
            cv::normalize(mat, normalized, 0, 255, cv::NORM_MINMAX, CV_8UC3);
            // BGR转RGB
            cv::Mat rgb;
            cv::cvtColor(normalized, rgb, cv::COLOR_BGR2RGB);
            return QImage(rgb.data, rgb.cols, rgb.rows,
                          static_cast<int>(rgb.step), QImage::Format_RGB888).copy();
        }
        default:
            qWarning("Unsupported format");
            return QImage();
        }
    }
public:
    ImgProcThread(){}
    void setScreenCaptureArea(int new_x1,int new_y1,int new_x2,int new_y2)
    {
        x1 = new_x1;
        y1 = new_y1;
        x2 = new_x2;
        y2 = new_y2;
    }
    void setComboboxShowImgIndex(int newComboboxShowImgIndex)
    {
        comboboxShowImgIndex = newComboboxShowImgIndex;
    }
signals:
    void sendQImg(QImage);
    void sendImgProcDuration(long long);
    void sendUpdateSignal();
protected:
    void run()override
    {
        // 开始计时
        std::chrono::steady_clock::time_point start;
        start = std::chrono::high_resolution_clock::now();//初始化赋值一次
        // 停止计时
        std::chrono::steady_clock::time_point end;
        end = std::chrono::high_resolution_clock::now();//初始化赋值一次
        long long duration;
        ScreenCapture s;
        cv::Mat screen;
        cv::Mat screen_gray;
        bool sendUpdateOnceToClear = false;
        while (!isInterruptionRequested())
        {
            //按下右键
            while ((GetAsyncKeyState(VK_RBUTTON) & 0x8000))
            {
                //原图
                screen = s.function_colorfulScreenshotByHandle(x1,y1,x2,y2);

                if(!screen.empty())
                {
                    //灰度图像
                    cv::cvtColor(screen, screen_gray, cv::COLOR_RGB2GRAY);

                    switch (comboboxShowImgIndex) {
                    case 0:{//原图
                        emit sendQImg(cvMatToQImage(screen));
                        break;
                    }
                    case 1:{//灰度图像
                        emit sendQImg(cvMatToQImage(screen_gray));
                        break;
                    }
                    case 2:{//灰度图像自适应二值化//高斯法
                        cv::Mat adaptive_gauss;
                        adaptiveThreshold(screen_gray, adaptive_gauss, 255, cv::ADAPTIVE_THRESH_GAUSSIAN_C, cv::THRESH_BINARY, 55, 0);
                        emit sendQImg(cvMatToQImage(adaptive_gauss));
                        break;
                    }
                    case 3:{//灰度图像自适应二值化//均值法
                        cv::Mat adaptive_mean;
                        adaptiveThreshold(screen_gray, adaptive_mean, 255, cv::ADAPTIVE_THRESH_MEAN_C, cv::THRESH_BINARY, 55, 0);
                        emit sendQImg(cvMatToQImage(adaptive_mean));
                        break;
                    }
                    case 4:{//均值滤波
                        cv::Mat result_3, result_9;  //存放含有椒盐噪声滤波结果，后面数字代表滤波器尺寸
                        //调用均值滤波函数blur()进行滤波
                        blur(screen, result_3, cv::Size(3, 3));
                        //blur(equalLena, result_9, Size(9, 9));

                        emit sendQImg(cvMatToQImage(result_3));
                        break;
                    }
                    case 5:{//方框滤波boxFilter()
                        cv::Mat resultNorm;
                        boxFilter(screen, resultNorm, -1, cv::Size(3, 3), cv::Point(-1, -1), true);  //进行归一化
                        //boxFilter(screen, result, -1, Size(3, 3), Point(-1, -1), false);  //不进行归一化

                        emit sendQImg(cvMatToQImage(resultNorm));
                        break;
                    }
                    case 6:{//方框滤波sqrBoxFilter()

                        //验证方框滤波算法的数据矩阵
                        float points[25] = { 1,2,3,4,5,
                                            6,7,8,9,10,
                                            11,12,13,14,15,
                                            16,17,18,19,20,
                                            21,22,23,24,25 };
                        cv::Mat data(5, 5, CV_32FC1, points);
                        //将CV_8U类型转换成CV_32F类型
                        cv::Mat equalLena_32F;
                        screen.convertTo(equalLena_32F, CV_32F, 1.0 / 255);
                        cv::Mat resultNorm, result, dataSqrNorm, dataSqr, equalLena_32FSqr;
                        //方框滤波sqrBoxFilter()
                        sqrBoxFilter(data, dataSqrNorm, -1, cv::Size(3, 3), cv::Point(-1, -1),
                                     true, cv::BORDER_CONSTANT);  //进行归一化
                        sqrBoxFilter(data, dataSqr, -1, cv::Size(3, 3), cv::Point(-1, -1),
                                     false, cv::BORDER_CONSTANT);  //不进行归一化
                        sqrBoxFilter(equalLena_32F, equalLena_32FSqr, -1, cv::Size(3, 3), cv::Point(-1, -1),
                                     true, cv::BORDER_CONSTANT);

                        emit sendQImg(cvMatToQImage(equalLena_32FSqr));
                        break;
                    }
                    case 7: { //HSV颜色提取
                        cv::Mat screen_negative;
                        cv::bitwise_not(screen, screen_negative); // 转为负片

                        // 转换为HSV颜色空间
                        cv::Mat hsv;
                        cv::cvtColor(screen_negative, hsv, cv::COLOR_BGR2HSV);

                        // 定义宽松的浅白色/浅色范围
                        // H: 任意色调 (0-180)
                        // S: 低饱和度 (0-50)，排除彩色
                        // V: 高亮度 (200-255)，确保是浅色
                        cv::Scalar lower_white = cv::Scalar(0, 0, 45);   // 宽松的浅白色下限
                        cv::Scalar upper_white = cv::Scalar(180, 120, 255); // 宽松的浅白色上限

                        // 创建掩码
                        cv::Mat mask;
                        cv::inRange(hsv, lower_white, upper_white, mask);

                        // 可选：进行形态学操作去除小噪点（保持宽松）
                        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
                        cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);

                        // 应用掩码到原图
                        cv::Mat result;
                        screen_negative.copyTo(result, mask);

                        // 对于非浅白色区域，可以设置为黑色或其他颜色
                        // cv::Mat background = cv::Mat::zeros(screen_negative.size(), screen_negative.type());
                        // background.copyTo(result, ~mask);

                        cv::bitwise_not(result, result); // 转为原片

                        emit sendQImg(cvMatToQImage(result));
                        break;
                    }
                    case 8:{//高阈值Canny
                        cv::Mat resultHigh;

                        //大阈值检测图像边缘
                        Canny(screen, resultHigh, 100, 200, 3);

                        emit sendQImg(cvMatToQImage(resultHigh));
                        break;
                    }
                    case 9:{//低阈值Canny
                        cv::Mat resultLow;

                        //小阈值检测图像边缘
                        Canny(screen, resultLow, 20, 40, 3);

                        emit sendQImg(cvMatToQImage(resultLow));
                        break;
                    }
                    case 10:{//高斯模糊后Canny
                        cv::Mat blurred, edges;
                        GaussianBlur(screen, blurred, cv::Size(3, 3), 5);
                        Canny(blurred, edges, 100, 200, 3);//Canny边缘检测不支持原地操作（in-place operation）resultG不能既是输入又是输出
                        emit sendQImg(cvMatToQImage(edges));
                        break;
                    }
                    case 11:{//HSV颜色提取 + 高阈值Canny
                        cv::Mat screen_negative;
                        cv::bitwise_not(screen, screen_negative); // 转为负片

                        // 转换为HSV颜色空间
                        cv::Mat hsv;
                        cv::cvtColor(screen_negative, hsv, cv::COLOR_BGR2HSV);

                        // 定义宽松的浅白色/浅色范围
                        // H: 任意色调 (0-180)
                        // S: 低饱和度 (0-50)，排除彩色
                        // V: 高亮度 (200-255)，确保是浅色
                        cv::Scalar lower_white = cv::Scalar(0, 0, 200);   // 宽松的浅白色下限
                        cv::Scalar upper_white = cv::Scalar(180, 50, 255); // 宽松的浅白色上限

                        // 创建掩码
                        cv::Mat mask;
                        cv::inRange(hsv, lower_white, upper_white, mask);

                        // 可选：进行形态学操作去除小噪点（保持宽松）
                        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
                        cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);

                        // 应用掩码到原图
                        cv::Mat result;
                        screen_negative.copyTo(result, mask);

                        // 对于非浅白色区域，可以设置为黑色或其他颜色
                        // cv::Mat background = cv::Mat::zeros(screen_negative.size(), screen_negative.type());
                        // background.copyTo(result, ~mask);

                        cv::bitwise_not(result, result); // 转为原片

                        cv::Mat resultHigh;

                        //大阈值检测图像边缘
                        Canny(result, resultHigh, 100, 200, 3);

                        emit sendQImg(cvMatToQImage(resultHigh));
                        break;
                    }
                    case 12:{//HSV颜色提取 + 低阈值Canny
                        cv::Mat screen_negative;
                        cv::bitwise_not(screen, screen_negative); // 转为负片

                        // 转换为HSV颜色空间
                        cv::Mat hsv;
                        cv::cvtColor(screen_negative, hsv, cv::COLOR_BGR2HSV);

                        // 定义宽松的浅白色/浅色范围
                        // H: 任意色调 (0-180)
                        // S: 低饱和度 (0-50)，排除彩色
                        // V: 高亮度 (200-255)，确保是浅色
                        cv::Scalar lower_white = cv::Scalar(0, 0, 200);   // 宽松的浅白色下限
                        cv::Scalar upper_white = cv::Scalar(180, 50, 255); // 宽松的浅白色上限

                        // 创建掩码
                        cv::Mat mask;
                        cv::inRange(hsv, lower_white, upper_white, mask);

                        // 可选：进行形态学操作去除小噪点（保持宽松）
                        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
                        cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);

                        // 应用掩码到原图
                        cv::Mat result;
                        screen_negative.copyTo(result, mask);

                        // 对于非浅白色区域，可以设置为黑色或其他颜色
                        // cv::Mat background = cv::Mat::zeros(screen_negative.size(), screen_negative.type());
                        // background.copyTo(result, ~mask);

                        cv::bitwise_not(result, result); // 转为原片

                        //低阈值Canny
                        cv::Mat resultLow;

                        //小阈值检测图像边缘
                        Canny(result, resultLow, 20, 40, 3);

                        emit sendQImg(cvMatToQImage(resultLow));
                        break;
                    }
                    case 13:{//HSV颜色提取 + 低阈值Canny
                        cv::Mat screen_negative;
                        cv::bitwise_not(screen, screen_negative); // 转为负片

                        // 转换为HSV颜色空间
                        cv::Mat hsv;
                        cv::cvtColor(screen_negative, hsv, cv::COLOR_BGR2HSV);

                        // 定义宽松的浅白色/浅色范围
                        // H: 任意色调 (0-180)
                        // S: 低饱和度 (0-50)，排除彩色
                        // V: 高亮度 (200-255)，确保是浅色
                        cv::Scalar lower_white = cv::Scalar(0, 0, 200);   // 宽松的浅白色下限
                        cv::Scalar upper_white = cv::Scalar(180, 50, 255); // 宽松的浅白色上限

                        // 创建掩码
                        cv::Mat mask;
                        cv::inRange(hsv, lower_white, upper_white, mask);

                        // 可选：进行形态学操作去除小噪点（保持宽松）
                        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
                        cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);

                        // 应用掩码到原图
                        cv::Mat result;
                        screen_negative.copyTo(result, mask);

                        // 对于非浅白色区域，可以设置为黑色或其他颜色
                        // cv::Mat background = cv::Mat::zeros(screen_negative.size(), screen_negative.type());
                        // background.copyTo(result, ~mask);

                        cv::bitwise_not(result, result); // 转为原片

                        //高斯模糊后Canny
                        cv::Mat blurred, edges;
                        GaussianBlur(result, blurred, cv::Size(3, 3), 5);
                        Canny(blurred, edges, 100, 200, 3);//Canny边缘检测不支持原地操作（in-place operation）resultG不能既是输入又是输出
                        emit sendQImg(cvMatToQImage(edges));
                        break;
                    }
                    case 14: { // 霍夫直线检测 - 只绘制严格平行X/Y轴线段
                        try {
                            if (screen.empty()) return;

                            cv::Mat gray, edge;
                            if (screen.channels() == 3) {
                                cv::cvtColor(screen, gray, cv::COLOR_BGR2GRAY);
                            } else {
                                gray = screen.clone();
                            }

                            // 边缘检测
                            cv::Canny(gray, edge, 80, 180, 3, false);
                            cv::threshold(edge, edge, 170, 255, cv::THRESH_BINARY);

                            // 霍夫直线检测
                            std::vector<cv::Vec4i> lines;
                            cv::HoughLinesP(edge, lines, 1, CV_PI / 180, 150, 30, 10);

                            // 创建结果图像
                            cv::Mat result;
                            cv::cvtColor(gray, result, cv::COLOR_GRAY2BGR);

                            // 只绘制严格水平或垂直的线段
                            for (size_t i = 0; i < lines.size(); i++) {
                                cv::Vec4i line = lines[i];
                                int x1 = line[0], y1 = line[1], x2 = line[2], y2 = line[3];

                                // 严格水平线（y坐标相同）
                                if (std::abs(y1 - y2) <= 2) {  // 允许2像素的容差
                                    cv::line(result,
                                             cv::Point(x1, y1),
                                             cv::Point(x2, y2),
                                             cv::Scalar(0, 0, 255),  // 红色水平线
                                             2);
                                }
                                // 严格垂直线（x坐标相同）
                                else if (std::abs(x1 - x2) <= 2) {  // 允许2像素的容差
                                    cv::line(result,
                                             cv::Point(x1, y1),
                                             cv::Point(x2, y2),
                                             cv::Scalar(0, 255, 0),  // 绿色垂直线
                                             2);
                                }
                            }

                            emit sendQImg(cvMatToQImage(result));

                        } catch (...) {
                            qWarning() << "霍夫直线检测异常";
                        }
                        break;
                    }
                    case 15: {
                        cv::Mat screen_negative;
                        cv::bitwise_not(screen, screen_negative); // 转为负片

                        // 创建结果矩阵
                        cv::Mat result = cv::Mat::zeros(screen_negative.size(), screen_negative.type());

                        // 遍历每个像素
                        for (int y = 0; y < screen_negative.rows; y++) {
                            for (int x = 0; x < screen_negative.cols; x++) {
                                cv::Vec3b pixel = screen_negative.at<cv::Vec3b>(y, x);
                                uchar b = pixel[0];
                                uchar g = pixel[1];
                                uchar r = pixel[2];

                                // 计算RGB三个通道的相似度（标准差）
                                double mean = (r + g + b) / 3.0;
                                double variance = ((r - mean)*(r - mean) +
                                                   (g - mean)*(g - mean) +
                                                   (b - mean)*(b - mean)) / 3.0;
                                double std_dev = std::sqrt(variance);

                                // 宽松的黑色检测条件：
                                // 1. RGB值相近（标准差小于阈值，表示颜色接近灰色）
                                // 2. 平均亮度较低（但不是纯黑，适应半透明情况）
                                bool is_near_black = (std_dev < 25) &&           // RGB值相近
                                                     (mean < 120) &&             // 整体较暗但非纯黑
                                                     (mean > 10);               // 排除纯黑/纯白

                                if (is_near_black) {
                                    result.at<cv::Vec3b>(y, x) = pixel; // 保留趋近于黑色的像素
                                }
                                // 其他像素在result中保持为黑色（0值）
                            }
                        }

                        // 可选：进行形态学操作去除小噪点
                        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
                        cv::morphologyEx(result, result, cv::MORPH_OPEN, kernel);

                        cv::bitwise_not(result, result); // 转为原片

                        emit sendQImg(cvMatToQImage(result));
                        break;
                    }
                    case 16: { // 基于灰度统计的阈值筛选
                        // 使用已存在的screen_gray灰度图
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        // 计算负片的平均灰度值
                        cv::Scalar mean_scalar = cv::mean(gray_negative);
                        double mean_value = mean_scalar[0];

                        // 计算负片的直方图中位数
                        std::vector<cv::Mat> images = {gray_negative};
                        std::vector<int> channels = {0};
                        std::vector<int> histSize = {256};
                        std::vector<float> ranges = {0, 256};

                        cv::Mat hist;
                        cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                        // 计算中位数
                        int total_pixels = gray_negative.rows * gray_negative.cols;
                        int median_count = total_pixels / 2;
                        int current_count = 0;
                        double median_value = 0;

                        for (int i = 0; i < 256; i++) {
                            current_count += hist.at<float>(i);
                            if (current_count >= median_count) {
                                median_value = i;
                                break;
                            }
                        }

                        // 使用中位数作为阈值，去除小于中位数的像素
                        cv::Mat mask;
                        cv::threshold(gray_negative, mask, median_value, 255, cv::THRESH_BINARY);

                        // 应用掩码到原负片
                        cv::Mat result_negative;
                        gray_negative.copyTo(result_negative, mask);

                        // 转为原片
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        // 输出统计信息用于调试
                        qDebug() << "负片平均灰度:" << mean_value << "中位数灰度:" << median_value;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 17: { // 简化版本：使用平均灰度值作为阈值
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        // 计算负片的平均灰度值
                        cv::Scalar mean_scalar = cv::mean(gray_negative);
                        double mean_value = mean_scalar[0];

                        // 使用平均灰度值作为阈值
                        cv::Mat mask;
                        cv::threshold(gray_negative, mask, mean_value, 255, cv::THRESH_BINARY);

                        // 应用掩码
                        cv::Mat result_negative;
                        gray_negative.copyTo(result_negative, mask);

                        // 转为原片
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        qDebug() << "使用的阈值:" << mean_value;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 18: { // 基于中位数分段的平均阈值筛选
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        // 计算负片的直方图中位数
                        std::vector<cv::Mat> images = {gray_negative};
                        std::vector<int> channels = {0};
                        std::vector<int> histSize = {256};
                        std::vector<float> ranges = {0, 256};

                        cv::Mat hist;
                        cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                        // 计算中位数
                        int total_pixels = gray_negative.rows * gray_negative.cols;
                        int median_count = total_pixels / 2;
                        int current_count = 0;
                        double median_value = 0;

                        for (int i = 0; i < 256; i++) {
                            current_count += hist.at<float>(i);
                            if (current_count >= median_count) {
                                median_value = i;
                                break;
                            }
                        }

                        // 计算白色段（大于中位数）的平均值
                        double white_sum = 0;
                        int white_count = 0;

                        for (int i = median_value + 1; i < 256; i++) {
                            white_sum += i * hist.at<float>(i);
                            white_count += hist.at<float>(i);
                        }

                        double white_mean = white_count > 0 ? white_sum / white_count : median_value;

                        // 使用白色段的平均值作为阈值，去除低于该值的颜色
                        cv::Mat mask;
                        cv::threshold(gray_negative, mask, white_mean, 255, cv::THRESH_BINARY);

                        // 应用掩码到原负片
                        cv::Mat result_negative;
                        gray_negative.copyTo(result_negative, mask);

                        // 转为原片
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        // 输出统计信息用于调试
                        qDebug() << "中位数:" << median_value << "白色段平均值:" << white_mean;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 19: { // 基于平均数分段的中位数阈值筛选
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        // 计算负片的平均灰度值
                        cv::Scalar mean_scalar = cv::mean(gray_negative);
                        double mean_value = mean_scalar[0];

                        // 计算负片的直方图
                        std::vector<cv::Mat> images = {gray_negative};
                        std::vector<int> channels = {0};
                        std::vector<int> histSize = {256};
                        std::vector<float> ranges = {0, 256};

                        cv::Mat hist;
                        cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                        // 计算白色段（大于平均数）的中位数
                        int white_total_count = 0;
                        for (int i = mean_value + 1; i < 256; i++) {
                            white_total_count += hist.at<float>(i);
                        }

                        int white_median_count = white_total_count / 2;
                        int current_count = 0;
                        double white_median_value = mean_value; // 默认值

                        for (int i = mean_value + 1; i < 256; i++) {
                            current_count += hist.at<float>(i);
                            if (current_count >= white_median_count) {
                                white_median_value = i;
                                break;
                            }
                        }

                        // 使用白色段的中位数作为阈值，去除低于该值的颜色
                        cv::Mat mask;
                        cv::threshold(gray_negative, mask, white_median_value, 255, cv::THRESH_BINARY);

                        // 应用掩码到原负片
                        cv::Mat result_negative;
                        gray_negative.copyTo(result_negative, mask);

                        // 转为原片
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        // 输出统计信息用于调试
                        qDebug() << "整体平均数:" << mean_value << "白色段中位数:" << white_median_value;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 20: { // 基于中位数分段的白色段中位数阈值筛选
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        // 计算负片的直方图中位数（第一中位数）
                        std::vector<cv::Mat> images = {gray_negative};
                        std::vector<int> channels = {0};
                        std::vector<int> histSize = {256};
                        std::vector<float> ranges = {0, 256};

                        cv::Mat hist;
                        cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                        // 计算整体中位数
                        int total_pixels = gray_negative.rows * gray_negative.cols;
                        int median_count = total_pixels / 2;
                        int current_count = 0;
                        double overall_median = 0;

                        for (int i = 0; i < 256; i++) {
                            current_count += hist.at<float>(i);
                            if (current_count >= median_count) {
                                overall_median = i;
                                break;
                            }
                        }

                        // 计算白色段（大于整体中位数）的中位数（即第三四分位数Q3）
                        int white_total_count = 0;
                        for (int i = overall_median + 1; i < 256; i++) {
                            white_total_count += hist.at<float>(i);
                        }

                        int white_median_count = white_total_count / 2;
                        current_count = 0;
                        double white_segment_median = overall_median; // 默认值

                        for (int i = overall_median + 1; i < 256; i++) {
                            current_count += hist.at<float>(i);
                            if (current_count >= white_median_count) {
                                white_segment_median = i;
                                break;
                            }
                        }

                        // 使用白色段的中位数作为阈值，去除低于该值的颜色
                        cv::Mat mask;
                        cv::threshold(gray_negative, mask, white_segment_median, 255, cv::THRESH_BINARY);

                        // 应用掩码到原负片
                        cv::Mat result_negative;
                        gray_negative.copyTo(result_negative, mask);

                        // 转为原片
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        // 输出统计信息用于调试
                        qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 21: { // 基于平均数分段的白色段平均数阈值筛选
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        // 计算负片的整体平均灰度值
                        cv::Scalar mean_scalar = cv::mean(gray_negative);
                        double overall_mean = mean_scalar[0];

                        // 计算负片的直方图
                        std::vector<cv::Mat> images = {gray_negative};
                        std::vector<int> channels = {0};
                        std::vector<int> histSize = {256};
                        std::vector<float> ranges = {0, 256};

                        cv::Mat hist;
                        cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                        // 计算白色段（大于整体平均数）的平均值
                        double white_sum = 0;
                        int white_count = 0;

                        for (int i = overall_mean + 1; i < 256; i++) {
                            float pixel_count = hist.at<float>(i);
                            white_sum += i * pixel_count;
                            white_count += pixel_count;
                        }

                        double white_segment_mean = white_count > 0 ? white_sum / white_count : overall_mean;

                        // 使用白色段的平均值作为阈值，去除低于该值的颜色
                        cv::Mat mask;
                        cv::threshold(gray_negative, mask, white_segment_mean, 255, cv::THRESH_BINARY);

                        // 应用掩码到原负片
                        cv::Mat result_negative;
                        gray_negative.copyTo(result_negative, mask);

                        // 转为原片
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        // 输出统计信息用于调试
                        qDebug() << "整体平均数:" << overall_mean << "白色段平均数:" << white_segment_mean;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 22: { // 基于中位数分段的白色段中位数阈值筛选 + 模板匹配 （假的，用的是原灰度图像）
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        // 计算负片的直方图中位数（第一中位数）
                        std::vector<cv::Mat> images = {gray_negative};
                        std::vector<int> channels = {0};
                        std::vector<int> histSize = {256};
                        std::vector<float> ranges = {0, 256};

                        cv::Mat hist;
                        cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                        // 计算整体中位数
                        int total_pixels = gray_negative.rows * gray_negative.cols;
                        int median_count = total_pixels / 2;
                        int current_count = 0;
                        double overall_median = 0;

                        for (int i = 0; i < 256; i++) {
                            current_count += hist.at<float>(i);
                            if (current_count >= median_count) {
                                overall_median = i;
                                break;
                            }
                        }

                        // 计算白色段（大于整体中位数）的中位数（即第三四分位数Q3）
                        int white_total_count = 0;
                        for (int i = overall_median + 1; i < 256; i++) {
                            white_total_count += hist.at<float>(i);
                        }

                        int white_median_count = white_total_count / 2;
                        current_count = 0;
                        double white_segment_median = overall_median; // 默认值

                        for (int i = overall_median + 1; i < 256; i++) {
                            current_count += hist.at<float>(i);
                            if (current_count >= white_median_count) {
                                white_segment_median = i;
                                break;
                            }
                        }

                        // 使用白色段的中位数作为阈值，去除低于该值的颜色
                        cv::Mat mask;
                        cv::threshold(gray_negative, mask, white_segment_median, 255, cv::THRESH_BINARY);

                        // 应用掩码到原负片
                        cv::Mat result_negative;
                        gray_negative.copyTo(result_negative, mask);

                        // 转为原片
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        // 将result_bgr转为源图像（复制原图用于模板匹配）
                        cv::Mat source_image = screen.clone();

                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(screen_gray, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(result_bgr, match_rect, cv::Scalar(0, 255, 0), 2);

                            // 可选：也在原图上绘制矩形用于对比
                            // cv::rectangle(source_image, match_rect, cv::Scalar(0, 255, 0), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 23: { // 直接将灰度图进行模板匹配

                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            //emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(screen_gray, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(screen_gray, match_rect, cv::Scalar(0, 255, 0), 2);

                            // 可选：也在原图上绘制矩形用于对比
                            // cv::rectangle(source_image, match_rect, cv::Scalar(0, 255, 0), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        //qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(screen_gray));
                        break;
                    }
                    case 24: { // 基于中位数分段的白色段中位数阈值筛选 + 模板匹配
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        // 计算负片的直方图中位数（第一中位数）
                        std::vector<cv::Mat> images = {gray_negative};
                        std::vector<int> channels = {0};
                        std::vector<int> histSize = {256};
                        std::vector<float> ranges = {0, 256};

                        cv::Mat hist;
                        cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                        // 计算整体中位数
                        int total_pixels = gray_negative.rows * gray_negative.cols;
                        int median_count = total_pixels / 2;
                        int current_count = 0;
                        double overall_median = 0;

                        for (int i = 0; i < 256; i++) {
                            current_count += hist.at<float>(i);
                            if (current_count >= median_count) {
                                overall_median = i;
                                break;
                            }
                        }

                        // 计算白色段（大于整体中位数）的中位数（即第三四分位数Q3）
                        int white_total_count = 0;
                        for (int i = overall_median + 1; i < 256; i++) {
                            white_total_count += hist.at<float>(i);
                        }

                        int white_median_count = white_total_count / 2;
                        current_count = 0;
                        double white_segment_median = overall_median; // 默认值

                        for (int i = overall_median + 1; i < 256; i++) {
                            current_count += hist.at<float>(i);
                            if (current_count >= white_median_count) {
                                white_segment_median = i;
                                break;
                            }
                        }

                        // 使用白色段的中位数作为阈值，去除低于该值的颜色
                        cv::Mat mask;
                        cv::threshold(gray_negative, mask, white_segment_median, 255, cv::THRESH_BINARY);

                        // 应用掩码到原负片
                        cv::Mat result_negative;
                        gray_negative.copyTo(result_negative, mask);

                        // 转为原片
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);


                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(result, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(result_bgr, match_rect, cv::Scalar(255, 0, 0), 2);

                            // 可选：也在原图上绘制矩形用于对比
                            // cv::rectangle(source_image, match_rect, cv::Scalar(0, 255, 0), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 25: { // 基于子矩阵灰度统计的阈值筛选
                        // 使用已存在的screen_gray灰度图
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        int grid_rows = 10;
                        int grid_cols = 10;

                        int sub_height = gray_negative.rows / grid_rows;
                        int sub_width = gray_negative.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result_negative = cv::Mat::zeros(gray_negative.size(), gray_negative.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算当前子矩阵的直方图中位数
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                int median_count = total_pixels / 2;
                                int current_count = 0;
                                double median_value = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        median_value = k;
                                        break;
                                    }
                                }

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat mask;
                                cv::threshold(submatrix, mask, median_value, 255, cv::THRESH_BINARY);

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                submatrix.copyTo(processed_submatrix, mask);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                                // 输出每个子矩阵的统计信息（可选，用于调试）
                                // cv::Scalar sub_mean = cv::mean(submatrix);
                                // qDebug() << "子矩阵(" << i << "," << j << ") 中位数:" << median_value << "平均灰度:" << sub_mean[0];
                            }
                        }

                        // 转为原片（非负片）
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 26: { // 基于子矩阵灰度统计的双重阈值筛选
                        // 使用已存在的screen_gray灰度图
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        int grid_rows = 20;
                        int grid_cols = 20;

                        int sub_height = gray_negative.rows / grid_rows;
                        int sub_width = gray_negative.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result_negative = cv::Mat::zeros(gray_negative.size(), gray_negative.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 第一次中位数筛选：计算当前子矩阵的直方图中位数
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算第一次中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                int median_count = total_pixels / 2;
                                int current_count = 0;
                                double first_median_value = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        first_median_value = k;
                                        break;
                                    }
                                }

                                // 第一次阈值筛选：去除小于中位数的像素，得到白段区域
                                cv::Mat first_mask;
                                cv::threshold(submatrix, first_mask, first_median_value, 255, cv::THRESH_BINARY);

                                cv::Mat white_segment;
                                submatrix.copyTo(white_segment, first_mask);

                                // cv::imshow("",white_segment);
                                // cv::waitKey(0);

                                // 第二次中位数筛选：对白段区域再次计算中位数
                                if (cv::countNonZero(first_mask) > 0) { // 确保白段区域有像素
                                    // 计算白段区域的直方图
                                    cv::Mat white_hist;
                                    cv::calcHist(std::vector<cv::Mat>{white_segment}, channels, cv::Mat(),
                                                 white_hist, histSize, ranges);

                                    // 计算第二次中位数（白段区域的中位数）
                                    int white_pixels = cv::countNonZero(first_mask);
                                    int white_median_count = white_pixels / 2;
                                    current_count = 0;
                                    double second_median_value = 0;

                                    for (int k = 0; k < 256; k++) {
                                        current_count += white_hist.at<float>(k);
                                        if (current_count >= white_median_count) {
                                            second_median_value = k;
                                            break;
                                        }
                                    }

                                    qDebug()<<"case26的second_median_value："<<QString::number(second_median_value);

                                    // 第二次阈值筛选：在白段区域内再次筛选
                                    cv::Mat second_mask;
                                    cv::threshold(white_segment, second_mask, second_median_value, 255, cv::THRESH_BINARY);

                                    // 应用第二次掩码
                                    cv::Mat final_white_segment;
                                    white_segment.copyTo(final_white_segment, second_mask);

                                    // 将最终处理后的子矩阵放回结果矩阵
                                    final_white_segment.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                               cv::Range(start_col, end_col)));

                                    // 输出调试信息（可选）
                                    // qDebug() << "子矩阵(" << i << "," << j << ") 第一次中位数:" << first_median_value
                                    //          << "第二次中位数:" << second_median_value
                                    //          << "白段像素数:" << white_pixels;
                                } else {
                                    // 如果没有白段像素，直接使用第一次筛选结果
                                    white_segment.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                         cv::Range(start_col, end_col)));
                                }
                            }
                        }

                        // 转为原片（非负片）
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        // 输出总体统计信息
                        qDebug() << "双重阈值筛选完成 - 网格:" << grid_rows << "x" << grid_cols;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 27:{//自己写子矩阵中位数*2
                        // 使用已存在的screen_gray灰度图
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        int grid_rows = 10;
                        int grid_cols = 10;

                        int sub_height = gray_negative.rows / grid_rows;
                        int sub_width = gray_negative.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result_negative = cv::Mat::zeros(gray_negative.size(), gray_negative.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                int median_count = total_pixels / 2;
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                // 计算白色段（大于整体中位数）的中位数（即第三四分位数Q3）
                                int white_total_count = 0;
                                for (int k = overall_median + 1; k < 256; k++) {
                                    white_total_count += hist.at<float>(k);
                                }

                                int white_median_count = white_total_count / 2;
                                current_count = 0;
                                double white_segment_median = overall_median; // 默认值

                                for (int k = overall_median + 1; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= white_median_count) {
                                        white_segment_median = k;
                                        break;
                                    }
                                }

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat mask;
                                cv::threshold(submatrix, mask, white_segment_median, 255, cv::THRESH_BINARY);

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                submatrix.copyTo(processed_submatrix, mask);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                            }
                        }

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                int median_count = total_pixels / 2;
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                // 计算白色段（大于整体中位数）的中位数（即第三四分位数Q3）
                                int white_total_count = 0;
                                for (int k = overall_median + 1; k < 256; k++) {
                                    white_total_count += hist.at<float>(k);
                                }

                                int white_median_count = white_total_count / 2;
                                current_count = 0;
                                double white_segment_median = overall_median; // 默认值

                                for (int k = overall_median + 1; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= white_median_count) {
                                        white_segment_median = k;
                                        break;
                                    }
                                }

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat mask;
                                cv::threshold(submatrix, mask, white_segment_median, 255, cv::THRESH_BINARY);

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                submatrix.copyTo(processed_submatrix, mask);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                            }
                        }

                        // 转为原片（非负片）
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }

                    case 28:{//自己写子矩阵中位数*2
                        // 使用已存在的screen_gray灰度图
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        int grid_rows = 20;
                        int grid_cols = 20;

                        int sub_height = gray_negative.rows / grid_rows;
                        int sub_width = gray_negative.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result_negative = cv::Mat::zeros(gray_negative.size(), gray_negative.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                int median_count = total_pixels / 2;
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                // 计算白色段（大于整体中位数）的中位数（即第三四分位数Q3）
                                int white_total_count = 0;
                                for (int k = overall_median + 1; k < 256; k++) {
                                    white_total_count += hist.at<float>(k);
                                }

                                int white_median_count = white_total_count / 2;
                                current_count = 0;
                                double white_segment_median = overall_median; // 默认值

                                for (int k = overall_median + 1; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= white_median_count) {
                                        white_segment_median = k;
                                        break;
                                    }
                                }

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat mask;
                                cv::threshold(submatrix, mask, white_segment_median, 255, cv::THRESH_BINARY);

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                submatrix.copyTo(processed_submatrix, mask);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                            }
                        }

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                int median_count = total_pixels / 2;
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                // 计算白色段（大于整体中位数）的中位数（即第三四分位数Q3）
                                int white_total_count = 0;
                                for (int k = overall_median + 1; k < 256; k++) {
                                    white_total_count += hist.at<float>(k);
                                }

                                int white_median_count = white_total_count / 2;
                                current_count = 0;
                                double white_segment_median = overall_median; // 默认值

                                for (int k = overall_median + 1; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= white_median_count) {
                                        white_segment_median = k;
                                        break;
                                    }
                                }

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat mask;
                                cv::threshold(submatrix, mask, white_segment_median, 255, cv::THRESH_BINARY);

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                submatrix.copyTo(processed_submatrix, mask);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                            }
                        }

                        // 转为原片（非负片）
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        /**/

                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            //emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(result, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(result, match_rect, cv::Scalar(0, 0, 255), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        //qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result));
                        break;
                    }

                    case 29:{//自己写子矩阵中位数*2
                        // 使用已存在的screen_gray灰度图
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        int grid_rows = 20;
                        int grid_cols = 20;

                        int sub_height = gray_negative.rows / grid_rows;
                        int sub_width = gray_negative.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result_negative = cv::Mat::zeros(gray_negative.size(), gray_negative.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                int median_count = total_pixels / 2;
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                // 计算白色段（大于整体中位数）的中位数（即第三四分位数Q3）
                                int white_total_count = 0;
                                for (int k = overall_median + 1; k < 256; k++) {
                                    white_total_count += hist.at<float>(k);
                                }

                                int white_median_count = white_total_count / 2;
                                current_count = 0;
                                double white_segment_median = overall_median; // 默认值

                                for (int k = overall_median + 1; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= white_median_count) {
                                        white_segment_median = k;
                                        break;
                                    }
                                }

                                //qDebug()<<"case29的white_segment_median："<<QString::number(white_segment_median);

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat mask;
                                cv::threshold(submatrix, mask, white_segment_median, 255, cv::THRESH_BINARY);

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                submatrix.copyTo(processed_submatrix, mask);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                            }
                        }

                        // 转为原片（非负片）
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        /**/

                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            //emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(result, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(result, match_rect, cv::Scalar(0, 0, 255), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        //qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result));
                        break;
                    }

                    case 30: { // case26的修复：基于子矩阵灰度统计的双重阈值筛选（修复版），26没有去掉第一遍后的像素。
                        // 使用已存在的screen_gray灰度图
                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        int grid_rows = 20;
                        int grid_cols = 20;

                        int sub_height = gray_negative.rows / grid_rows;
                        int sub_width = gray_negative.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result_negative = cv::Mat::zeros(gray_negative.size(), gray_negative.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 第一次中位数筛选：计算当前子矩阵的直方图中位数
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算第一次中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                int median_count = total_pixels / 2;
                                int current_count = 0;
                                double first_median_value = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        first_median_value = k;
                                        break;
                                    }
                                }

                                // 第一次阈值筛选：去除小于中位数的像素，得到白段区域
                                cv::Mat first_mask;
                                cv::threshold(submatrix, first_mask, first_median_value, 255, cv::THRESH_BINARY);

                                cv::Mat white_segment;
                                submatrix.copyTo(white_segment, first_mask);

                                // 第二次中位数筛选：对白段区域再次计算中位数
                                if (cv::countNonZero(first_mask) > 0) { // 确保白段区域有像素
                                    // 修复：只对非零像素计算中位数
                                    std::vector<uchar> valid_pixels;
                                    for (int r = 0; r < white_segment.rows; r++) {
                                        for (int c = 0; c < white_segment.cols; c++) {
                                            uchar pixel = white_segment.at<uchar>(r, c);
                                            if (pixel > 0) {  // 只考虑非零像素
                                                valid_pixels.push_back(pixel);
                                            }
                                        }
                                    }

                                    double second_median_value = first_median_value; // 默认值

                                    if (!valid_pixels.empty()) {
                                        // 对有效像素排序求中位数
                                        std::sort(valid_pixels.begin(), valid_pixels.end());
                                        second_median_value = valid_pixels[valid_pixels.size() / 2];

                                        // 确保第二次阈值比第一次高
                                        if (second_median_value <= first_median_value) {
                                            second_median_value = first_median_value + 1;
                                        }
                                    }

                                    qDebug() << "case26的second_median_value：" << QString::number(second_median_value)
                                             << "有效像素数:" << valid_pixels.size();

                                    // 第二次阈值筛选：在白段区域内再次筛选
                                    cv::Mat second_mask;
                                    cv::threshold(white_segment, second_mask, second_median_value, 255, cv::THRESH_BINARY);

                                    // 应用第二次掩码
                                    cv::Mat final_white_segment;
                                    white_segment.copyTo(final_white_segment, second_mask);

                                    // 将最终处理后的子矩阵放回结果矩阵
                                    final_white_segment.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                               cv::Range(start_col, end_col)));

                                } else {
                                    // 如果没有白段像素，直接使用第一次筛选结果
                                    white_segment.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                         cv::Range(start_col, end_col)));
                                }
                            }
                        }

                        // 转为原片（非负片）
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        // 输出总体统计信息
                        qDebug() << "双重阈值筛选完成 - 网格:" << grid_rows << "x" << grid_cols;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 31:{//直接取75%，非线性数据下，与Q3等价吗？

                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        int grid_rows = 20;
                        int grid_cols = 20;

                        int sub_height = gray_negative.rows / grid_rows;
                        int sub_width = gray_negative.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result_negative = cv::Mat::zeros(gray_negative.size(), gray_negative.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                int median_count = total_pixels * 0.75f;
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                double white_segment_median = overall_median; // 默认值

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat mask;
                                cv::threshold(submatrix, mask, white_segment_median, 255, cv::THRESH_BINARY);

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                submatrix.copyTo(processed_submatrix, mask);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                            }
                        }

                        // 转为原片（非负片）
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        /**/

                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            //emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(result, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(result_bgr, match_rect, cv::Scalar(0, 0, 255), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        //qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 32:{//直接取90%

                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        int grid_rows = 20;
                        int grid_cols = 20;

                        int sub_height = gray_negative.rows / grid_rows;
                        int sub_width = gray_negative.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result_negative = cv::Mat::zeros(gray_negative.size(), gray_negative.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                // int median_count = total_pixels * 0.75f;
                                int median_count = total_pixels * 0.90f;//90%
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                double white_segment_median = overall_median; // 默认值

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat mask;
                                cv::threshold(submatrix, mask, white_segment_median, 255, cv::THRESH_BINARY);

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                submatrix.copyTo(processed_submatrix, mask);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                            }
                        }

                        // 转为原片（非负片）
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        /**/

                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            //emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(result, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(result_bgr, match_rect, cv::Scalar(0, 0, 255), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        //qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 33:{//33阈值80%，负片+BINARY+掩码应用+负片

                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        int grid_rows = 20;
                        int grid_cols = 20;

                        int sub_height = gray_negative.rows / grid_rows;
                        int sub_width = gray_negative.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result_negative = cv::Mat::zeros(gray_negative.size(), gray_negative.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                // int median_count = total_pixels * 0.75f;
                                int median_count = total_pixels * 0.80f;//80%
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                double white_segment_median = overall_median; // 默认值

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat mask;
                                cv::threshold(submatrix, mask, white_segment_median, 255, cv::THRESH_BINARY);

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                submatrix.copyTo(processed_submatrix, mask);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                            }
                        }

                        // 转为原片（非负片）
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        /**/

                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            //emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(result, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(result_bgr, match_rect, cv::Scalar(0, 0, 255), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        //qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 34:{//34阈值20%，BINARY_INV+掩码应用

                        int grid_rows = 20;
                        int grid_cols = 20;

                        int sub_height = screen_gray.rows / grid_rows;
                        int sub_width = screen_gray.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result = cv::Mat::zeros(screen_gray.size(), screen_gray.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? screen_gray.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? screen_gray.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = screen_gray(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                // int median_count = total_pixels * 0.75f;
                                int median_count = total_pixels * 0.20f;//20%
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                double white_segment_median = overall_median; // 默认值

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat mask;
                                cv::threshold(submatrix, mask, white_segment_median, 255, cv::THRESH_BINARY_INV);

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                submatrix.copyTo(processed_submatrix, mask);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                            }
                        }

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        /**/

                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            //emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(result, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(result_bgr, match_rect, cv::Scalar(0, 0, 255), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        //qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 35:{//35阈值80%，负片+TOZERO+负片

                        cv::Mat gray_negative;
                        cv::bitwise_not(screen_gray, gray_negative); // 转为负片

                        int grid_rows = 20;
                        int grid_cols = 20;

                        int sub_height = gray_negative.rows / grid_rows;
                        int sub_width = gray_negative.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result_negative = cv::Mat::zeros(gray_negative.size(), gray_negative.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? gray_negative.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? gray_negative.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = gray_negative(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                // int median_count = total_pixels * 0.75f;
                                int median_count = total_pixels * 0.80f;//80%
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                double white_segment_median = overall_median; // 默认值

                                // 使用中位数作为阈值，去除小于中位数的像素
                                cv::Mat processed_submatrix;
                                cv::threshold(submatrix, processed_submatrix, white_segment_median, 255, cv::THRESH_TOZERO);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result_negative(cv::Range(start_row, end_row),
                                                                           cv::Range(start_col, end_col)));

                            }
                        }

                        // 转为原片（非负片）
                        cv::Mat result;
                        cv::bitwise_not(result_negative, result);

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        /**/

                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            //emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(result, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(result_bgr, match_rect, cv::Scalar(0, 0, 255), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        //qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    case 36:{//34阈值20%，BINARY_TRUNC

                        int grid_rows = 20;
                        int grid_cols = 20;

                        int sub_height = screen_gray.rows / grid_rows;
                        int sub_width = screen_gray.cols / grid_cols;

                        // 创建结果矩阵（负片形式）
                        cv::Mat result = cv::Mat::zeros(screen_gray.size(), screen_gray.type());

                        // 遍历所有子矩阵
                        for (int i = 0; i < grid_rows; i++) {
                            for (int j = 0; j < grid_cols; j++) {
                                // 计算子矩阵的边界
                                int start_row = i * sub_height;
                                int end_row = (i == grid_rows - 1) ? screen_gray.rows : (i + 1) * sub_height;
                                int start_col = j * sub_width;
                                int end_col = (j == grid_cols - 1) ? screen_gray.cols : (j + 1) * sub_width;

                                // 提取子矩阵
                                cv::Mat submatrix = screen_gray(cv::Range(start_row, end_row),
                                                                cv::Range(start_col, end_col));

                                // 计算负片的直方图中位数（第一中位数）
                                std::vector<cv::Mat> images = {submatrix};
                                std::vector<int> channels = {0};
                                std::vector<int> histSize = {256};
                                std::vector<float> ranges = {0, 256};

                                cv::Mat hist;
                                cv::calcHist(images, channels, cv::Mat(), hist, histSize, ranges);

                                // 计算整体中位数
                                int total_pixels = submatrix.rows * submatrix.cols;
                                // int median_count = total_pixels * 0.75f;
                                int median_count = total_pixels * 0.20f;//20%
                                int current_count = 0;
                                double overall_median = 0;

                                for (int k = 0; k < 256; k++) {
                                    current_count += hist.at<float>(k);
                                    if (current_count >= median_count) {
                                        overall_median = k;
                                        break;
                                    }
                                }

                                double white_segment_median = overall_median; // 默认值

                                // 应用掩码到当前子矩阵
                                cv::Mat processed_submatrix;
                                cv::threshold(submatrix, processed_submatrix, white_segment_median, 255, cv::THRESH_TRUNC);

                                // 将处理后的子矩阵放回结果矩阵
                                processed_submatrix.copyTo(result(cv::Range(start_row, end_row),
                                                                  cv::Range(start_col, end_col)));

                            }
                        }

                        // 转换为3通道图像用于显示
                        cv::Mat result_bgr;
                        cv::cvtColor(result, result_bgr, cv::COLOR_GRAY2BGR);

                        /**/

                        // 读取模板图像
                        cv::Mat templ = cv::imread("templ.jpg", cv::IMREAD_GRAYSCALE);
                        if (templ.empty()) {
                            qDebug() << "无法加载模板图像 templ.jpg";
                            //emit sendQImg(cvMatToQImage(result_bgr));
                            break;
                        }

                        // 模板匹配
                        cv::Mat match_result;
                        cv::matchTemplate(result, templ, match_result, cv::TM_CCOEFF_NORMED);

                        // 寻找最佳匹配位置
                        double minVal, maxVal;
                        cv::Point minLoc, maxLoc;
                        cv::minMaxLoc(match_result, &minVal, &maxVal, &minLoc, &maxLoc);

                        // 设置匹配阈值（可根据需要调整）
                        double match_threshold = 0.0;
                        if (maxVal >= match_threshold) {
                            // 在result_bgr上绘制绿色矩形
                            cv::Rect match_rect(maxLoc.x, maxLoc.y, templ.cols, templ.rows);
                            cv::rectangle(result_bgr, match_rect, cv::Scalar(0, 0, 255), 2);

                            qDebug() << "找到匹配，相似度:" << maxVal << "位置:" << maxLoc.x << "," << maxLoc.y;
                        } else {
                            qDebug() << "未找到足够相似的匹配，最高相似度:" << maxVal;
                        }

                        // 输出统计信息用于调试
                        //qDebug() << "整体中位数:" << overall_median << "白色段中位数(Q3):" << white_segment_median;

                        emit sendQImg(cvMatToQImage(result_bgr));
                        break;
                    }
                    default:
                        break;
                    }

                    if(!sendUpdateOnceToClear)
                    {
                        sendUpdateOnceToClear = true;
                    }
                }
                else
                {
                    qDebug()<<"截取的图像为空";

                    emit sendQImg(QImage());
                }





                /*
                switch (comboboxShowImgIndex) {
                case 0:
                {
                    // 三通道红色图片
                    cv::Mat redImage(100, 100, CV_8UC3, cv::Scalar(0, 0, 255));
                    emit sendQImg(cvMatToQImage(redImage));
                }
                break;

                case 1:
                {
                    // 单通道灰度图 (测试你的灰度转换函数)
                    cv::Mat grayImage(100, 100, CV_8UC1, cv::Scalar(128)); // 单通道，灰度值128
                    emit sendQImg(cvMatToQImage(grayImage));
                }
                break;

                default:
                    break;
                }
                */
                /*
                测试透明图片：
                要点：
1、sendQImg(cvMatToQImage(cv::imread("C:\\Users\\lwm\\Desktop\\1.png", cv::IMREAD_UNCHANGED)
2、        case CV_8UC4: { // BGRA彩色图 - 修正版本
            // 重要：需要将BGRA转换为RGBA，背景仍透明，但是色彩通道错乱
            cv::Mat rgba;
            cv::cvtColor(mat, rgba, cv::COLOR_BGRA2RGBA);
            return QImage(rgba.data, rgba.cols, rgba.rows,
                          static_cast<int>(rgba.step), QImage::Format_RGBA8888).copy();
        }
3、显示窗口setAttribute(Qt::WA_TranslucentBackground);
                //透明图片必须要：, cv::IMREAD_UNCHANGED
                emit sendQImg(cvMatToQImage(cv::imread("C:\\Users\\lwm\\Desktop\\1.png", cv::IMREAD_UNCHANGED)));
*/



                // 停止计时
                end = std::chrono::high_resolution_clock::now();
                // 计算持续时间并转换为毫秒
                duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
                // 发送图像处理耗时
                emit sendImgProcDuration(duration);
                // 开始计时
                start = std::chrono::high_resolution_clock::now();

                emit sendUpdateSignal();
                Sleep(1);
            }
            if(sendUpdateOnceToClear)
            {
                sendUpdateOnceToClear = false;

                emit sendQImg(QImage());

                emit sendImgProcDuration(66576657);

                emit sendUpdateSignal();
            }

            Sleep(1);
        }
    }


};



#endif // IMGPROCTHREAD_H
