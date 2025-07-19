#include "hk_burn_flash_tool.h"
#include "./ui_hk_burn_flash_tool.h"
#include <QMessageBox>
#include <QDateTime>

HK_Burn_Flash_Tool::HK_Burn_Flash_Tool(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::HK_Burn_Flash_Tool)
{
    ui->setupUi(this);
    on_refreshButton_clicked();
}

HK_Burn_Flash_Tool::~HK_Burn_Flash_Tool()
{
    delete ui;
}
void HK_Burn_Flash_Tool::on_refreshButton_clicked()
{
    ui->portComboBox->clear();
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts())
        ui->portComboBox->addItem(info.portName());
}

void HK_Burn_Flash_Tool::on_openButton_clicked()
{
    if (serial.isOpen()) {
        serial.close();
        ui->openButton->setText("打开串口");
        ui->statusLabel->setText("串口已关闭");
        return;
    }

    QString portName = ui->portComboBox->currentText();
    serial.setPortName(portName);
    serial.setBaudRate(QSerialPort::Baud115200);
    serial.setDataBits(QSerialPort::Data8);
    serial.setParity(QSerialPort::NoParity);
    serial.setStopBits(QSerialPort::OneStop);
    serial.setFlowControl(QSerialPort::NoFlowControl);

    if (!serial.open(QIODevice::ReadWrite)) {
        QMessageBox::critical(this, "错误", "无法打开串口");
        return;
    }

    ui->openButton->setText("关闭串口");
    ui->statusLabel->setText("串口已打开：" + portName);
}



