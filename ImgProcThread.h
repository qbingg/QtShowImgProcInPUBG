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
protected:
    void run()override
    {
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

                if(screen.empty())
                {
                    qDebug()<<"截取的图像为空";

                    emit sendQImg(QImage());

                    Sleep(100);//continue会跳过while最后一行的Sleep，在这里防止循环过多

                    continue;//图像为空，不执行下面操作
                }

                //灰度图像
                cv::cvtColor(screen, screen_gray, cv::COLOR_RGB2GRAY);

                //灰度图像自适应二值化
                cv::Mat adaptive_mean, adaptive_gauss;
                adaptiveThreshold(screen_gray, adaptive_mean, 255, cv::ADAPTIVE_THRESH_MEAN_C, cv::THRESH_BINARY, 55, 0);
                adaptiveThreshold(screen_gray, adaptive_gauss, 255, cv::ADAPTIVE_THRESH_GAUSSIAN_C, cv::THRESH_BINARY, 55, 0);

                //******************************************************
                //下面操作与Opencv图像处理无关。****************************
                //******************************************************
                switch (comboboxShowImgIndex) {
                case 0:
                    emit sendQImg(cvMatToQImage(screen));
                    break;
                case 1:
                    emit sendQImg(cvMatToQImage(screen_gray));
                    break;
                case 2://高斯法
                    emit sendQImg(cvMatToQImage(adaptive_gauss));
                    break;
                case 3://均值法
                    emit sendQImg(cvMatToQImage(adaptive_mean));
                    break;
                default:
                    break;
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

                if(!sendUpdateOnceToClear)
                {
                    sendUpdateOnceToClear = true;
                }
                Sleep(1);
            }
            if(sendUpdateOnceToClear)
            {
                sendUpdateOnceToClear = false;

                emit sendQImg(QImage());
            }

            Sleep(1);
        }
    }


};



#endif // IMGPROCTHREAD_H
