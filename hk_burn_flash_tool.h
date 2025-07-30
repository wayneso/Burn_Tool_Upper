#ifndef HK_BURN_FLASH_TOOL_H
#define HK_BURN_FLASH_TOOL_H

#include <QWidget>
#include <QSerialPort>
#include <QSerialPortInfo>

QT_BEGIN_NAMESPACE
namespace Ui {
class HK_Burn_Flash_Tool;
}
QT_END_NAMESPACE

class HK_Burn_Flash_Tool : public QWidget
{
    Q_OBJECT

public:
    HK_Burn_Flash_Tool(QWidget *parent = nullptr);
    ~HK_Burn_Flash_Tool();

private slots:
    void on_openButton_clicked();
    void onSerialDataReceived();
    void processSerialBuffer();

    void on_refreshButton_clicked();

    void on_eraseButton_clicked();

    void on_addbinButton_clicked();

    void on_writetoflashButton_clicked();

private:
    Ui::HK_Burn_Flash_Tool *ui;
    QSerialPort serial;
    bool writeAckReceived = false;
};
#endif // HK_BURN_FLASH_TOOL_H
