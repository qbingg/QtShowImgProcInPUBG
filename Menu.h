#ifndef MENU_H
#define MENU_H

#include "ShowImgWidget.h"

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class Menu;
}
QT_END_NAMESPACE

class Menu : public QMainWindow
{
    Q_OBJECT

public:
    Menu(QWidget *parent = nullptr);
    ~Menu();

private slots:
    void on_btnStart_clicked(bool checked);

    void on_comboBoxShowImg_activated(int index);

private:
    Ui::Menu *ui;

    ShowImgWidget *m_ShowImgWidget=nullptr;

protected:
    void closeEvent(QCloseEvent* event) override;
};
#endif // MENU_H
