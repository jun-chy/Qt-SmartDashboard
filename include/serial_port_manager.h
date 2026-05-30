#ifndef SERIAL_PORT_MANAGER_H
#define SERIAL_PORT_MANAGER_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTimer>

/**
 * @brief 串口管理器 - 封装 QSerialPort，提供串口通信管理
 *
 * 负责自动扫描可用串口、配置串口参数、打开/关闭连接、
 * 异步收发数据，并通过信号槽机制通知外部模块。
 */
class SerialPortManager : public QObject
{
    Q_OBJECT

public:
    // 串口配置参数结构体
    struct PortConfig {
        QString portName;          // 端口名（如 "COM3"、"/dev/ttyUSB0"）
        qint32 baudRate;          // 波特率（默认 115200）
        QSerialPort::DataBits dataBits;       // 数据位（默认 8）
        QSerialPort::Parity parity;           // 校验位（默认 None）
        QSerialPort::StopBits stopBits;       // 停止位（默认 1）
        QSerialPort::FlowControl flowControl; // 流控（默认 None）
    };

    explicit SerialPortManager(QObject *parent = nullptr);
    ~SerialPortManager();

    // 扫描可用串口列表
    QStringList availablePorts() const;

    // 获取默认配置
    PortConfig defaultConfig() const;

    // 连接操作
    bool openPort(const PortConfig &config);
    void closePort();
    bool isOpen() const;

    // 数据发送
    qint64 sendData(const QByteArray &data);

    // 获取当前配置
    PortConfig currentConfig() const;

    // 获取最后错误信息
    QString lastError() const;

signals:
    // 串口连接状态变化信号
    void connectionChanged(bool connected);

    // 原始数据到达信号
    void dataReceived(const QByteArray &data);

    // 错误发生信号
    void errorOccurred(const QString &error);

    // 数据发送完成信号
    void dataSent(qint64 bytesWritten);

    // 可用串口列表变化信号
    void portsUpdated(const QStringList &ports);

private slots:
    void onReadyRead();
    void onError(QSerialPort::SerialPortError error);

private:
    QSerialPort *m_serialPort;     // Qt 串口对象
    PortConfig m_config;           // 当前配置
    QByteArray m_readBuffer;      // 读取缓冲区
    QTimer *m_scanTimer;           // 端口扫描定时器
    QString m_lastError;           // 最后错误信息

    static const int kScanInterval = 2000;  // 端口扫描间隔 ms
};

#endif // SERIAL_PORT_MANAGER_H
