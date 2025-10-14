#ifndef SHOWIMGWIDGET_H
#define SHOWIMGWIDGET_H

#include "ImgProcThread.h"
#include<QWidget>
#include <qpainter.h>
class ShowImgWidget : public QWidget
{
    Q_OBJECT
private:
    QImage show_qimg;

    // 开始计时
    std::chrono::steady_clock::time_point start;

    // 停止计时
    std::chrono::steady_clock::time_point end;

    long long painting_duration = 6658;
public:
    explicit ShowImgWidget(QWidget *parent = nullptr);
    ~ShowImgWidget();
    void changeThreadComboboxShowImgIndex(int index);
protected:
    void paintEvent(QPaintEvent* event) override;

signals:



    //子线程
private:
    ImgProcThread m_ImgProcThread;

    long long imgProc_duration = 6657;
public:
    void startThread();
    void stopThread();
private slots:
    void receiveQImg(QImage new_show_qimg);
    void receiveImgProcDuration(long long new_imgProc_duration);
    void receiveUpdateSignal();//发送数据和更新信号解耦
};

#endif // SHOWIMGWIDGET_H
