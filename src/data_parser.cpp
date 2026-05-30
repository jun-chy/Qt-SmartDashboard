/**
 * @file data_parser.cpp
 * @brief 协议解析器实现 - 帧头检测、CRC校验、JSON解析
 *
 * 数据帧格式：[0xAA][0x55][JSON数据][CRC16低][CRC16高][0x0D][0x0A]
 * JSON 格式：{"T":25.3,"H":65.2,"L":450,"P":1013.25,"ts":123456}
 */

#include "data_parser.h"

#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>

// 构造函数
DataParser::DataParser(QObject *parent)
    : QObject(parent)
    , m_totalFramesReceived(0)
    , m_totalFramesParsed(0)
    , m_totalFramesError(0)
{
}

// 析构函数
DataParser::~DataParser()
{
}

// 喂入原始数据
void DataParser::feedData(const QByteArray &data)
{
    m_buffer.append(data);

    // 限制缓冲区大小，防止内存溢出
    if (m_buffer.size() > kMaxFrameSize * 2) {
        m_buffer = m_buffer.right(kMaxFrameSize);
    }

    // 尝试从缓冲区中提取完整帧
    parseBuffer();
}

// 清空缓冲区
void DataParser::reset()
{
    m_buffer.clear();
    m_totalFramesReceived = 0;
    m_totalFramesParsed = 0;
    m_totalFramesError = 0;
}

// 获取统计信息
int DataParser::totalFramesReceived() const { return m_totalFramesReceived; }
int DataParser::totalFramesParsed() const { return m_totalFramesParsed; }
int DataParser::totalFramesError() const { return m_totalFramesError; }

// 解析缓冲区，查找完整帧
void DataParser::parseBuffer()
{
    while (m_buffer.size() >= 6) {  // 最小帧长度 = 2(帧头) + 1(JSON最小) + 2(CRC) + 2(帧尾)
        // 查找帧头 0xAA 0x55
        int headerPos = -1;
        for (int i = 0; i < m_buffer.size() - 1; i++) {
            if (static_cast<quint8>(m_buffer[i]) == kFrameHeader1 &&
                static_cast<quint8>(m_buffer[i + 1]) == kFrameHeader2) {
                headerPos = i;
                break;
            }
        }

        // 未找到帧头，丢弃前面所有数据
        if (headerPos < 0) {
            m_buffer.clear();
            break;
        }

        // 丢弃帧头之前的无效数据
        if (headerPos > 0) {
            m_buffer.remove(0, headerPos);
        }

        // 尝试提取完整帧
        if (tryExtractFrame()) {
            m_totalFramesReceived++;
        } else {
            // 帧不完整，等待更多数据
            break;
        }
    }
}

// 尝试提取完整帧
bool DataParser::tryExtractFrame()
{
    // 检查是否有帧尾 0x0D 0x0A
    int tailPos = -1;
    for (int i = 4; i < m_buffer.size() - 1; i++) {
        if (static_cast<quint8>(m_buffer[i]) == kFrameTail1 &&
            static_cast<quint8>(m_buffer[i + 1]) == kFrameTail2) {
            tailPos = i;
            break;
        }
    }

    if (tailPos < 0) {
        return false;  // 帧不完整
    }

    // 检查帧长度是否合理（帧头2 + JSON + CRC2 + 帧尾2 = tailPos + 2）
    // CRC 在帧尾前 2 字节
    int jsonEndPos = tailPos - 2;
    if (jsonEndPos < 2) {
        // 帧太短，丢弃帧头
        m_buffer.remove(0, 2);
        m_totalFramesError++;
        return true;  // 返回 true 表示已处理这个帧头
    }

    // 提取 JSON 数据部分（跳过帧头 2 字节）
    QByteArray jsonData = m_buffer.mid(2, jsonEndPos - 2);

    // 提取 CRC 校验码（帧尾前 2 字节，小端序）
    quint8 crcLow = static_cast<quint8>(m_buffer[tailPos - 2]);
    quint8 crcHigh = static_cast<quint8>(m_buffer[tailPos - 1]);
    quint16 receivedCRC = (static_cast<quint16>(crcHigh) << 8) | crcLow;

    // 计算本地 CRC（对 JSON 数据部分计算）
    quint16 calculatedCRC = crc16CCITT(
        reinterpret_cast<const quint8 *>(jsonData.constData()), jsonData.size());

    // 验证 CRC
    if (receivedCRC != calculatedCRC) {
        m_totalFramesError++;
        emit parseError(QString("CRC校验失败: 接收=0x%1, 计算=0x%2")
                        .arg(receivedCRC, 4, 16, QChar('0'))
                        .arg(calculatedCRC, 4, 16, QChar('0')));
        // 丢弃这个帧，继续查找下一个帧头
        m_buffer.remove(0, tailPos + 2);
        return true;
    }

    // 解析 JSON 数据
    QJsonParseError jsonError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData, &jsonError);

    if (jsonError.error != QJsonParseError::NoError) {
        m_totalFramesError++;
        emit parseError(QString("JSON解析错误: %1").arg(jsonError.errorString()));
        m_buffer.remove(0, tailPos + 2);
        return true;
    }

    if (!doc.isObject()) {
        m_totalFramesError++;
        emit parseError("JSON数据格式错误：需要对象类型");
        m_buffer.remove(0, tailPos + 2);
        return true;
    }

    QJsonObject obj = doc.object();

    // 提取传感器数据
    SensorData data;
    data.temperature = obj.contains("T") ? obj["T"].toDouble(0.0) : 0.0;
    data.humidity = obj.contains("H") ? obj["H"].toDouble(0.0) : 0.0;
    data.light = obj.contains("L") ? obj["L"].toDouble(0.0) : 0.0;
    data.pressure = obj.contains("P") ? obj["P"].toDouble(0.0) : 0.0;
    data.timestamp = obj.contains("ts") ? static_cast<quint32>(obj["ts"].toInt(0)) : 0;

    m_totalFramesParsed++;

    // 从缓冲区中移除已处理的帧
    m_buffer.remove(0, tailPos + 2);

    // 发出解析成功信号
    emit sensorDataParsed(data);

    return true;
}

// CRC16-CCITT 校验算法
quint16 DataParser::crc16CCITT(const quint8 *data, int len)
{
    quint16 crc = 0xFFFF;

    for (int i = 0; i < len; i++) {
        crc ^= static_cast<quint16>(data[i]) << 8;

        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}
