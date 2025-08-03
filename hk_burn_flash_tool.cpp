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
    // serial.setBaudRate(QSerialPort::Baud115200);
    // serial.setBaudRate(230400);
    serial.setBaudRate(2000000);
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

// void HK_Burn_Flash_Tool::onSerialDataReceived()
// {
//     QByteArray data = serial.readAll();
//     recvBuffer.append(data);

//     // 先处理文本行（以换行符为分割），并显示到recvTextEdit
//     while (true)
//     {
//         int index = recvBuffer.indexOf(QByteArray::fromHex("20010720"));
//         if (index != -1)
//         {
//             writeAckReceived = true;
//             // 移除这段信号，避免重复触发
//             recvBuffer.remove(0, index + 2);
//         }
//         int newlineIndex = recvBuffer.indexOf('\n');
//         if (newlineIndex == -1)
//             break;  // 没有完整行，等待下一次接收

//         QByteArray line = recvBuffer.left(newlineIndex + 1);
//         recvBuffer.remove(0, newlineIndex + 1);

//         QString text = QString::fromUtf8(line).trimmed();
//         ui->recvTextEdit->append(text);
//     }
// }
void HK_Burn_Flash_Tool::onSerialDataReceived()
{
    // 接收串口数据
    QByteArray data = serial.readAll();
    if (!data.isEmpty())
    {
        // 将数据追加到缓冲区
        recvBuffer.append(data);

        // 有新数据时才触发处理逻辑
        processSerialBuffer();
    }
}

void HK_Burn_Flash_Tool::processSerialBuffer()
{
    int index = recvBuffer.indexOf(QByteArray::fromHex("20010720"));
    if (index != -1)
    {
        writeAckReceived = true;                         // 设置标志
        recvBuffer.remove(0, index + 4);                 // 移除整个标志
    }

    // 按行处理数据（以换行符分割）
    while (true)
    {
        int newlineIndex = recvBuffer.indexOf('\n');
        if (newlineIndex == -1)
            break;  // 没有完整一行，退出处理

        // 提取当前完整一行（包含换行符）
        QByteArray line = recvBuffer.left(newlineIndex + 1);
        recvBuffer.remove(0, newlineIndex + 1);

        // 转换为字符串并去除首尾空白
        QString text = QString::fromUtf8(line).trimmed();

        // 使用信号方式安全更新 UI（避免在非主线程中操作控件）
        QMetaObject::invokeMethod(ui->recvTextEdit, [=]() {
            ui->recvTextEdit->append(text);
        }, Qt::QueuedConnection);
    }
}

void HK_Burn_Flash_Tool::on_addbinButton_clicked()
{
    binData.clear();
    ui->progressBar->setValue(static_cast<int>(0));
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

    ui->binstatusLabel->setText(QString("已加载：%1（%2字节）(共%3个数据包)")
                                    .arg(QFileInfo(fileName).fileName())
                                    .arg(binData.size())
                                    .arg(binData.size() / DATA_SIZE));
    uint32_t checksum_all = 0;
    for (int var = 0; var < binData.size(); ++var) {
        checksum_all += static_cast<uint8_t>(binData[var]);
    }

    QString hexStr = QString("%1").arg(checksum_all, 8, 16, QChar('0')).toUpper();  // 转成8位大写十六进制字符串

    // 插入空格，假设从后面第4位开始分隔（高4位 + 空格 + 低4位）
    QString formatted = QString("%1 %2").arg(hexStr.left(4)).arg(hexStr.right(4));

    ui->recvTextEdit->append("已加载bin文件Checksum（0x）：" + formatted);
    ui->recvTextEdit->append("请使用RTD TOOL检查bin文件Checksum是否一致");

}


void HK_Burn_Flash_Tool::on_eraseButton_clicked()
{
    int totalSize = binData.size();
    int totalChunks = (totalSize + 255) / 256;  // 向上取整
    uint32_t baseAddr = 0x000000;  // 起始地址
    uint32_t checksum = 0;
    uint8_t data[DATA_SIZE] = {0};

    uint32_t endAddr = 0x1F0000;
    // 准备擦除命令数组
    uint8_t addr[3] = {
        static_cast<uint8_t>((endAddr >> 16) & 0xFF),  // 地址高字节 (bits 23-16)
        static_cast<uint8_t>((endAddr >> 8) & 0xFF),   // 地址中字节 (bits 15-8)
        static_cast<uint8_t>(endAddr & 0xFF)           // 地址低字节 (bits 7-0)
    };

    checksum  = Calc_Checksum(data, DATA_SIZE);
    uint8_t checksum_buf[4] = {
        static_cast<uint8_t>((checksum >> 24) & 0xFF),
        static_cast<uint8_t>((checksum >> 16) & 0xFF),
        static_cast<uint8_t>((checksum >> 8) & 0xFF),
        static_cast<uint8_t>(checksum & 0xFF)
    };
    QByteArray Erase_Chip_Array;

    // 初始化结构体
    init_bin_data(&Bin_Data, ERASE_CHIP_ORDER, addr, data, checksum_buf);
    Erase_Chip_Array.append(Bin_Data.header);
    Erase_Chip_Array.append(Bin_Data.order);
    Erase_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.addr), sizeof(Bin_Data.addr));
    Erase_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.data), sizeof(Bin_Data.data));
    Erase_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.checksum), sizeof(Bin_Data.checksum));
    Erase_Chip_Array.append(Bin_Data.end);
    serial.write(Erase_Chip_Array);
}
void HK_Burn_Flash_Tool::on_writetoflashButton_clicked()
{
    ui->recvTextEdit->append("开始写入Bin文件...");
    ui->recvTextEdit->append("留意下方写入进度条，写入过程中切勿操作!!!");
    // 开始计时
    QElapsedTimer totalTimer;
    totalTimer.start();

    QByteArray Write_Chip_Array;
    QByteArray Finish_Chip_Array;
    int totalSize = binData.size();
    int totalChunks = (totalSize + DATA_SIZE - 1) / DATA_SIZE;
    uint32_t baseAddr = 0x000000;
    const int timeout = 2000;

    for (int chunkIndex = 0; chunkIndex < totalChunks; ++chunkIndex)
    {
        Write_Chip_Array.clear();
        uint32_t currentAddr = baseAddr + chunkIndex * DATA_SIZE;
        int remainSize = totalSize - chunkIndex * DATA_SIZE;
        int currentChunkSize = remainSize > DATA_SIZE ? DATA_SIZE : remainSize;

        uint8_t addr[3] = {
            static_cast<uint8_t>((currentAddr >> 16) & 0xFF),
            static_cast<uint8_t>((currentAddr >> 8) & 0xFF),
            static_cast<uint8_t>(currentAddr & 0xFF)
        };

        uint8_t data[DATA_SIZE] = {0};
        memcpy(data, binData.constData() + chunkIndex * DATA_SIZE, currentChunkSize);

        uint32_t checksum = Calc_Checksum(data, DATA_SIZE);
        uint8_t checksum_buf[4] = {
            static_cast<uint8_t>((checksum >> 24) & 0xFF),
            static_cast<uint8_t>((checksum >> 16) & 0xFF),
            static_cast<uint8_t>((checksum >> 8) & 0xFF),
            static_cast<uint8_t>(checksum & 0xFF)
        };

        init_bin_data(&Bin_Data, SENT_BIN_DATA_ORDER, addr, data, checksum_buf);
        Write_Chip_Array.append(Bin_Data.header);
        Write_Chip_Array.append(Bin_Data.order);
        Write_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.addr), sizeof(Bin_Data.addr));
        Write_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.data), sizeof(Bin_Data.data));
        Write_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.checksum), sizeof(Bin_Data.checksum));
        Write_Chip_Array.append(Bin_Data.end);
        serial.write(Write_Chip_Array);

        writeAckReceived = false;
        QElapsedTimer timer;
        timer.start();
        bool writeSuccess = false;

        while (timer.elapsed() < timeout)
        {
            if (writeAckReceived)
            {
                writeSuccess = true;
                break;
            }
            QCoreApplication::processEvents(QEventLoop::AllEvents, 1000);
        }

        if (writeSuccess)
        {
            double progress = ((chunkIndex + 1.0) / totalChunks) * 100.0;
            ui->progressBar->setValue(static_cast<int>(progress));
        }
        else
        {
            QMessageBox::critical(this, "错误", QString("第 %1 包写入失败，超时无回应").arg(chunkIndex + 1));
            return;
        }
    }

    // 写入成功后提示
    QMessageBox::information(this, "完成", "所有数据已成功写入 Flash！");

    // ✅ 获取耗时（单位：秒）
    qint64 elapsed_ms = totalTimer.elapsed();
    double elapsed_seconds = elapsed_ms / 1000.0;
    ui->recvTextEdit->append(QString("总耗时：%1 秒").arg(elapsed_seconds, 0, 'f', 2));  // 保留 2 位小数

    // ======================== 后续发送 FINISH 包逻辑不变 ========================

    const uint32_t eraseBlockSize = 65536;
    uint32_t endAddr = baseAddr + totalSize;

    if (endAddr % eraseBlockSize != 0)
        endAddr = ((endAddr / eraseBlockSize) + 1) * eraseBlockSize;

    const uint32_t maxFlashAddr = 0xFFFFFF;
    if (endAddr > maxFlashAddr)
        endAddr = maxFlashAddr;

    uint8_t addr[3] = {
        static_cast<uint8_t>((endAddr >> 16) & 0xFF),
        static_cast<uint8_t>((endAddr >> 8) & 0xFF),
        static_cast<uint8_t>(endAddr & 0xFF)
    };

    uint8_t data[DATA_SIZE] = {0};
    uint8_t checksum_buf[4] = {0};
    init_bin_data(&Bin_Data, FINISH_ORDER, addr, data, checksum_buf);

    Finish_Chip_Array.append(Bin_Data.header);
    Finish_Chip_Array.append(Bin_Data.order);
    Finish_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.addr), sizeof(Bin_Data.addr));
    Finish_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.data), sizeof(Bin_Data.data));
    Finish_Chip_Array.append(reinterpret_cast<const char*>(Bin_Data.checksum), sizeof(Bin_Data.checksum));
    Finish_Chip_Array.append(Bin_Data.end);
    serial.write(Finish_Chip_Array);
}





