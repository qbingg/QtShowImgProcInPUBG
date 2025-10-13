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
public:
    void startThread();
    void stopThread();
private slots:
    void receiveQImg(QImage new_show_qimg);
};

#endif // SHOWIMGWIDGET_H
