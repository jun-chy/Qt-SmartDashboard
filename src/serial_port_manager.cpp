/**
 * @file serial_port_manager.cpp
 * @brief 串口管理器实现 - 自动扫描端口、打开/关闭、发送/接收
 */

#include "serial_port_manager.h"

#include <QDebug>

// 构造函数
SerialPortManager::SerialPortManager(QObject *parent)
    : QObject(parent)
    , m_serialPort(new QSerialPort(this))
    , m_lastError(QString())
{
    // 设置默认配置
    m_config.portName = "";
    m_config.baudRate = QSerialPort::Baud115200;
    m_config.dataBits = QSerialPort::Data8;
    m_config.parity = QSerialPort::NoParity;
    m_config.stopBits = QSerialPort::OneStop;
    m_config.flowControl = QSerialPort::NoFlowControl;

    // 串口就绪信号 -> 读取数据
    connect(m_serialPort, &QSerialPort::readyRead,
            this, &SerialPortManager::onReadyRead);

    // 错误信号
    connect(m_serialPort, &QSerialPort::errorOccurred,
            this, &SerialPortManager::onError);

    // 定时扫描可用端口
    m_scanTimer = new QTimer(this);
    m_scanTimer->setInterval(kScanInterval);
    connect(m_scanTimer, &QTimer::timeout, this, [this]() {
        emit portsUpdated(availablePorts());
    });
    m_scanTimer->start();
}

// 析构函数
SerialPortManager::~SerialPortManager()
{
    closePort();
    m_scanTimer->stop();
}

// 扫描可用串口
QStringList SerialPortManager::availablePorts() const
{
    QStringList portNames;
    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();

    for (const QSerialPortInfo &info : ports) {
        portNames << info.portName();
    }

    return portNames;
}

// 获取默认配置
SerialPortManager::PortConfig SerialPortManager::defaultConfig() const
{
    PortConfig config;
    config.baudRate = QSerialPort::Baud115200;
    config.dataBits = QSerialPort::Data8;
    config.parity = QSerialPort::NoParity;
    config.stopBits = QSerialPort::OneStop;
    config.flowControl = QSerialPort::NoFlowControl;
    return config;
}

// 打开串口
bool SerialPortManager::openPort(const PortConfig &config)
{
    // 如果已打开，先关闭
    if (m_serialPort->isOpen()) {
        closePort();
    }

    m_config = config;
    m_serialPort->setPortName(config.portName);
    m_serialPort->setBaudRate(config.baudRate);
    m_serialPort->setDataBits(config.dataBits);
    m_serialPort->setParity(config.parity);
    m_serialPort->setStopBits(config.stopBits);
    m_serialPort->setFlowControl(config.flowControl);

    if (m_serialPort->open(QIODevice::ReadWrite)) {
        m_readBuffer.clear();
        m_lastError.clear();
        qDebug() << "串口已打开:" << config.portName
                 << "波特率:" << config.baudRate;
        emit connectionChanged(true);
        return true;
    } else {
        m_lastError = m_serialPort->errorString();
        qWarning() << "串口打开失败:" << m_lastError;
        return false;
    }
}

// 关闭串口
void SerialPortManager::closePort()
{
    if (m_serialPort->isOpen()) {
        m_serialPort->close();
        m_readBuffer.clear();
        qDebug() << "串口已关闭";
        emit connectionChanged(false);
    }
}

// 是否已打开
bool SerialPortManager::isOpen() const
{
    return m_serialPort->isOpen();
}

// 发送数据
qint64 SerialPortManager::sendData(const QByteArray &data)
{
    if (!m_serialPort->isOpen()) {
        m_lastError = "串口未打开";
        emit errorOccurred(m_lastError);
        return -1;
    }

    qint64 written = m_serialPort->write(data);
    if (written > 0) {
        m_serialPort->flush();
        emit dataSent(written);
    } else {
        m_lastError = m_serialPort->errorString();
        emit errorOccurred(m_lastError);
    }
    return written;
}

// 获取当前配置
SerialPortManager::PortConfig SerialPortManager::currentConfig() const
{
    return m_config;
}

// 获取最后错误
QString SerialPortManager::lastError() const
{
    return m_lastError;
}

// 串口数据就绪槽函数
void SerialPortManager::onReadyRead()
{
    QByteArray data = m_serialPort->readAll();
    if (!data.isEmpty()) {
        m_readBuffer.append(data);
        // 立即通知外部有数据到达
        emit dataReceived(data);
    }
}

// 串口错误槽函数
void SerialPortManager::onError(QSerialPort::SerialPortError error)
{
    if (error != QSerialPort::NoError && error != QSerialPort::TimeoutError) {
        m_lastError = m_serialPort->errorString();
        emit errorOccurred(m_lastError);

        // 资源错误时自动断开
        if (error == QSerialPort::ResourceError ||
            error == QSerialPort::DeviceError) {
            qWarning() << "串口资源错误，自动断开:" << m_lastError;
            closePort();
        }
    }
}
