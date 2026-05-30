#ifndef DATA_PARSER_H
#define DATA_PARSER_H

#include <QObject>

#include "mainwindow.h"

/**
 * @brief 数据协议解析器 - 解析 STM32 上报的传感器数据帧
 *
 * 数据帧格式：[0xAA][0x55][JSON数据][CRC16低][CRC16高][0x0D][0x0A]
 * JSON 示例：{"T":25.3,"H":65.2,"L":450,"P":1013.25,"ts":123456}
 *
 * 支持帧头检测、CRC16校验、JSON字段解析，
 * 通过信号槽通知解析结果。
 */
class DataParser : public QObject
{
    Q_OBJECT

public:
    explicit DataParser(QObject *parent = nullptr);
    ~DataParser();

    // 喂入原始数据（来自串口管理器）
    void feedData(const QByteArray &data);

    // 清空解析缓冲区
    void reset();

    // 获取统计信息
    int totalFramesReceived() const;
    int totalFramesParsed() const;
    int totalFramesError() const;

signals:
    // 成功解析一帧传感器数据
    void sensorDataParsed(const SensorData &data);

    // 解析错误（CRC校验失败、JSON格式错误等）
    void parseError(const QString &error);

private:
    // 帧同步与解析
    void parseBuffer();
    bool tryExtractFrame();
    bool verifyCRC(const QByteArray &frame);

    // CRC16-CCITT 校验算法
    static quint16 crc16CCITT(const quint8 *data, int len);

    QByteArray m_buffer;           // 解析缓冲区
    int m_totalFramesReceived;     // 总接收帧数
    int m_totalFramesParsed;       // 成功解析帧数
    int m_totalFramesError;        // 错误帧数

    // 帧协议常量
    static const quint8 kFrameHeader1 = 0xAA;    // 帧头字节1
    static const quint8 kFrameHeader2 = 0x55;    // 帧头字节2
    static const quint8 kFrameTail1 = 0x0D;      // 帧尾字节1（CR）
    static const quint8 kFrameTail2 = 0x0A;      // 帧尾字节2（LF）
    static const int kMaxFrameSize = 512;         // 最大帧长度
};

#endif // DATA_PARSER_H
