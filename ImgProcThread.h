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
