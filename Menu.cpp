#include "Menu.h"
#include "ui_Menu.h"

Menu::Menu(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::Menu)
{
    ui->setupUi(this);

    ui->btnStart->setCheckable(true);// 启用可选中状态
    on_btnStart_clicked(false);// 初始化按钮文本，手动调用一次
}

Menu::~Menu()
{
    delete ui;
}

void Menu::on_btnStart_clicked(bool checked)
{
    ui->btnStart->setText(checked ? "停止运行" : "开始运行");

    if(checked)
    {
        qDebug()<<"正在运行";

        m_ShowImgWidget = new ShowImgWidget();
        m_ShowImgWidget->changeThreadComboboxShowImgIndex(ui->comboBoxShowImg->currentIndex());
        m_ShowImgWidget->startThread();
        m_ShowImgWidget->show();
    }
    else
    {
        qDebug()<<"未在运行";

        if(m_ShowImgWidget)
        {
            m_ShowImgWidget->stopThread();
            m_ShowImgWidget->close();
            delete m_ShowImgWidget;
            m_ShowImgWidget=nullptr;
        }

    }
}


void Menu::on_comboBoxShowImg_activated(int index)
{
    if(m_ShowImgWidget)
    {
        m_ShowImgWidget->changeThreadComboboxShowImgIndex(index);
    }
}

void Menu::closeEvent(QCloseEvent *event)
{
    //如果程序正在运行状态
    if (ui->btnStart->isChecked()) {
        ui->btnStart->click();//模拟手动按下“停止运行”，自动改变check状态并触发槽函数
    }
}

