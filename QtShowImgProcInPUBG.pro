QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    ShowImgWidget.cpp \
    main.cpp \
    Menu.cpp

HEADERS += \
    ImgProcThread.h \
    Menu.h \
    ScreenCapture.h \
    ShowImgWidget.h

FORMS += \
    Menu.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

# Qt配置opencv
# 添加库->外部库->
# 库文件：opencv_world480.lib
# 包含路径include文件夹
# 勾选Windows
# 链接：动态
# 为debug版本添加'd'作为后缀
win32:CONFIG(release, debug|release): LIBS += -L$$PWD/../../../../Softwares/SEenvironment/opencv/build/x64/vc16/lib/ -lopencv_world480
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/../../../../Softwares/SEenvironment/opencv/build/x64/vc16/lib/ -lopencv_world480d
INCLUDEPATH += $$PWD/../../../../Softwares/SEenvironment/opencv/build/include
DEPENDPATH += $$PWD/../../../../Softwares/SEenvironment/opencv/build/include

# include<Windows.h>
LIBS += -luser32 -lgdi32
