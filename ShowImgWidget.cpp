#include "ShowImgWidget.h"

ShowImgWidget::ShowImgWidget(QWidget *parent)
    : QWidget(parent, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
{
    setWindowTitle("ShowImgWidget");

    setAttribute(Qt::WA_TranslucentBackground);

    //确定截图区域，不考虑窗口缩放倍率
    //在这设置，与线程类统一
    int x1 = 696;
    int y1 =135;
    int x2 = 1870;
    int y2 =1170;
    // int x2 = 1600;
    // int y2 =1000;
    resize(x2-x1,y2-y1);
    move(x1,y1);//窗口默认居中，而我的截图位置不居中，需要手动设置位置

    m_ImgProcThread.setScreenCaptureArea(x1,y1,x2,y2);

    //绑定子线程的槽函数：接受信号
    connect(&m_ImgProcThread,&ImgProcThread::sendQImg,this,&ShowImgWidget::receiveQImg);
    connect(&m_ImgProcThread,&ImgProcThread::sendImgProcDuration,this,&ShowImgWidget::receiveImgProcDuration);
    connect(&m_ImgProcThread,&ImgProcThread::sendUpdateSignal,this,&ShowImgWidget::receiveUpdateSignal);

    start = std::chrono::high_resolution_clock::now();//初始化赋值一次

    end = std::chrono::high_resolution_clock::now();//初始化赋值一次
}

ShowImgWidget::~ShowImgWidget()
{

}

void ShowImgWidget::changeThreadComboboxShowImgIndex(int index)
{
    m_ImgProcThread.setComboboxShowImgIndex(index);
}

void ShowImgWidget::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);

    if(!show_qimg.isNull())
    {
        // 保持宽高比缩放显示
        QPixmap pixmap = QPixmap::fromImage(show_qimg);
        QPixmap scaledPixmap = pixmap.scaled(this->size(),
                                             Qt::KeepAspectRatio,
                                             Qt::SmoothTransformation);

        // 居中显示
        int x = (width() - scaledPixmap.width()) / 2;
        int y = (height() - scaledPixmap.height()) / 2;
        painter.drawPixmap(x, y, scaledPixmap);
    }

    // 画绿色边框
    QPen pen(Qt::green, 2);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(rect().adjusted(1, 1, -1, -1));  // 向内缩进1像素，避免边缘被裁剪

    //显示耗时
    painter.setPen(Qt::green);
    QFont font1;
    font1.setPointSizeF(15);
    painter.setFont(font1);
    QString str ="图像处理耗时：\t"+ QString::number(imgProc_duration);
    painter.drawText(5,20 , str);

    // 停止计时
    end = std::chrono::high_resolution_clock::now();
    // 计算持续时间并转换为毫秒
    painting_duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    // 开始计时
    start = std::chrono::high_resolution_clock::now();
    QString str2 ="图片绘制耗时：\t"+ QString::number(painting_duration);
    painter.drawText(5,20 *2 , str2);

    QWidget::paintEvent(event);
}

void ShowImgWidget::startThread()
{
    m_ImgProcThread.start();
}

void ShowImgWidget::stopThread()
{
    m_ImgProcThread.requestInterruption(); // 通知子线程退出
    m_ImgProcThread.wait();                // 等待线程安全结束
}

void ShowImgWidget::receiveQImg(QImage new_show_qimg)
{
    show_qimg=new_show_qimg;
    //update();
}

void ShowImgWidget::receiveImgProcDuration(long long new_imgProc_duration)
{
    imgProc_duration = new_imgProc_duration;
    //update();
}

void ShowImgWidget::receiveUpdateSignal()
{
    update();
}
