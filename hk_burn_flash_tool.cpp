#include "hk_burn_flash_tool.h"
#include "./ui_hk_burn_flash_tool.h"
#include <QMessageBox>
#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include "HK_Protocol.h"

QByteArray recvBuffer;
Bin_Data_t Bin_Data = {0};
QByteArray binData;

HK_Burn_Flash_Tool::HK_Burn_Flash_Tool(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::HK_Burn_Flash_Tool)
{
    ui->setupUi(this);
    on_refreshButton_clicked();
    connect(&serial, &QSerialPort::readyRead,
            this, &HK_Burn_Flash_Tool::onSerialDataReceived);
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

    // 读取所有可用数据
    QByteArray data = serial.readAll();

    // 处理接收到的数据（根据实际需求修改）
    QString receivedText = QString::fromUtf8(data);
    ui->recvTextEdit->append(receivedText);  // 假设有一个textEdit用于显示接收数据
}

void HK_Burn_Flash_Tool::onSerialDataReceived()
{
    recvBuffer.append(serial.readAll()); // 将收到的数据追加到缓冲区

    // 如果包含换行符，则处理一整行
    while (recvBuffer.contains('\n')) {
        int index = recvBuffer.indexOf('\n');                // 找到换行位置
        QByteArray line = recvBuffer.left(index + 1);        // 取出一整行
        recvBuffer.remove(0, index + 1);                     // 从缓存中移除已处理的部分

        QString text = QString::fromUtf8(line);
        ui->recvTextEdit->append(text.trimmed());            // 去掉末尾换行后再显示
    }
}


void HK_Burn_Flash_Tool::on_addbinButton_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this,
                                                    tr("选择Bin文件"),
                                                    QDir::homePath(),
                                                    tr("Bin Files (*.bin)"));

    if (fileName.isEmpty())
        return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        QMessageBox::warning(this, tr("错误"), tr("无法打开文件：%1").arg(fileName));
        return;
    }

    // 读取文件内容到 QByteArray
    binData = file.readAll();
    file.close();

    ui->binstatusLabel->setText(QString("已加载：%1（%2 字节）")
                                    .arg(QFileInfo(fileName).fileName())
                                    .arg(binData.size()));
}


void HK_Burn_Flash_Tool::on_eraseButton_clicked()
{
    QByteArray Erase_Chip_Array;
    uint8_t addr[3] = {0x00, 0x00, 0x00};
    uint8_t data[256] = {0};
    // 初始化结构体
    init_bin_data(&Bin_Data, ERASE_CHIP_ORDER, addr, data);
    Erase_Chip_Array.append(Bin_Data.header);
    Erase_Chip_Array.append(Bin_Data.order);
    Erase_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.addr), sizeof(Bin_Data.addr));
    Erase_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.data), sizeof(Bin_Data.data));
    Erase_Chip_Array.append(Bin_Data.checksum);
    Erase_Chip_Array.append(Bin_Data.end);
    serial.write(Erase_Chip_Array);
    ui->recvTextEdit->append("Flash全擦除需要1~2分钟，擦除期间切勿操作");
}


void HK_Burn_Flash_Tool::on_writetoflashButton_clicked()
{
    QByteArray Write_Chip_Array;
    // 假设 binData 是你上一步读入的 QByteArray
    int totalSize = binData.size();
    int totalChunks = (totalSize + 255) / 256;  // 向上取整

    uint32_t baseAddr = 0x000000;  // 起始地址

    for (int i = 0; i < totalChunks; ++i)
    {
        QByteArray Write_Chip_Array;

        // 填充结构体数据
        Bin_Data_t Bin_Data;
        Bin_Data.header = 0x11;
        Bin_Data.order  = SENT_BIN_DATA_ORDER;

        // 设置地址（转成 3 字节小端序）
        uint32_t addr = baseAddr + i * 256;
        Bin_Data.addr[0] = (addr >> 0) & 0xFF;
        Bin_Data.addr[1] = (addr >> 8) & 0xFF;
        Bin_Data.addr[2] = (addr >> 16) & 0xFF;

        // 拷贝数据（最后一包不足 256 也没关系，自动补 0）
        memset(Bin_Data.data, 0xFF, sizeof(Bin_Data.data));  // 默认填充 0xFF
        int copySize = qMin(256, totalSize - i * 256);
        memcpy(Bin_Data.data, binData.data() + i * 256, copySize);

        // 计算 checksum（XOR 从 header 到 data，共 1+1+3+256 字节）
        uint8_t checksum = Bin_Data.header ^ Bin_Data.order;
        for (int j = 0; j < 3; ++j) checksum ^= Bin_Data.addr[j];
        for (int j = 0; j < 256; ++j) checksum ^= Bin_Data.data[j];
        Bin_Data.checksum = checksum;

        // 尾部标志
        Bin_Data.end = 0x21;

        // 封装成 QByteArray
        Write_Chip_Array.append(Bin_Data.header);
        Write_Chip_Array.append(Bin_Data.order);
        Write_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.addr), sizeof(Bin_Data.addr));
        Write_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.data), sizeof(Bin_Data.data));
        Write_Chip_Array.append(Bin_Data.checksum);
        Write_Chip_Array.append(Bin_Data.end);

        // 发送数据
        serial.write(Write_Chip_Array);

        // 可加延时或等待 ACK（如果需要）
        // QThread::msleep(10);
    }

}

