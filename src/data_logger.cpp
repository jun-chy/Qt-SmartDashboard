/**
 * @file data_logger.cpp
 * @brief 数据记录器实现 - 按天生成CSV文件、带时间戳记录、回放控制
 */

#include "data_logger.h"

#include <QDebug>
#include <QFileInfo>

// 构造函数
DataLogger::DataLogger(QObject *parent)
    : QObject(parent)
    , m_logDirectory("logs")
    , m_logFile(nullptr)
    , m_logStream(nullptr)
    , m_isLogging(false)
    , m_headerWritten(false)
    , m_replayFile(nullptr)
    , m_replayStream(nullptr)
    , m_replayTimer(new QTimer(this))
    , m_replaySpeed(1.0)
    , m_isReplaying(false)
    , m_isPaused(false)
    , m_replayTotalRows(0)
    , m_replayCurrentRow(0)
{
    // 回放定时器
    m_replayTimer->setInterval(50);  // 默认 50ms 间隔
    connect(m_replayTimer, &QTimer::timeout, this, &DataLogger::replayNextRow);
}

// 析构函数
DataLogger::~DataLogger()
{
    stopLogging();
    stopReplay();
}

// 设置日志目录
void DataLogger::setLogDirectory(const QString &dir)
{
    m_logDirectory = dir;
}

// 确保日志目录存在
bool DataLogger::ensureLogDirectoryExists()
{
    QDir dir(m_logDirectory);
    if (!dir.exists()) {
        return dir.mkpath(".");
    }
    return true;
}

// 生成日志文件路径（按日期）
QString DataLogger::generateLogFilePath() const
{
    QString date = QDateTime::currentDateTime().toString("yyyyMMdd");
    QString baseName = QString("sensor_data_%1.csv").arg(date);
    return m_logDirectory + "/" + baseName;
}

// 开始记录
bool DataLogger::startLogging()
{
    if (m_isLogging) {
        return false;
    }

    if (!ensureLogDirectoryExists()) {
        emit logError("无法创建日志目录: " + m_logDirectory);
        return false;
    }

    m_currentLogFilePath = generateLogFilePath();

    m_logFile = new QFile(m_currentLogFilePath);
    // 追加模式打开，如果文件不存在则创建
    if (!m_logFile->open(QIODevice::Append | QIODevice::Text)) {
        emit logError("无法打开日志文件: " + m_currentLogFilePath);
        delete m_logFile;
        m_logFile = nullptr;
        return false;
    }

    m_logStream = new QTextStream(m_logFile);

    // 检查文件是否为空（决定是否写入表头）
    m_headerWritten = (m_logFile->size() > 0);
    if (!m_headerWritten) {
        *m_logStream << "timestamp,datetime,temperature,humidity,light,pressure\n";
        m_logStream->flush();
        m_headerWritten = true;
    }

    m_isLogging = true;
    qDebug() << "数据记录开始:" << m_currentLogFilePath;
    emit loggingChanged(true);
    return true;
}

// 停止记录
void DataLogger::stopLogging()
{
    if (!m_isLogging) {
        return;
    }

    m_isLogging = false;

    if (m_logStream) {
        delete m_logStream;
        m_logStream = nullptr;
    }

    if (m_logFile) {
        m_logFile->close();
        delete m_logFile;
        m_logFile = nullptr;
    }

    qDebug() << "数据记录停止:" << m_currentLogFilePath;
    emit loggingChanged(false);
}

// 是否正在记录
bool DataLogger::isLogging() const
{
    return m_isLogging;
}

// 记录一条数据
void DataLogger::logData(const SensorData &data)
{
    if (!m_isLogging || !m_logStream) {
        return;
    }

    QString datetime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");

    *m_logStream << data.timestamp << ","
                 << datetime << ","
                 << data.temperature << ","
                 << data.humidity << ","
                 << data.light << ","
                 << data.pressure << "\n";

    // 定期刷新到磁盘（每 10 次写入刷新一次）
    static int flushCounter = 0;
    if (++flushCounter >= 10) {
        m_logStream->flush();
        flushCounter = 0;
    }
}

// 开始回放
bool DataLogger::startReplay(const QString &filePath)
{
    if (m_isReplaying) {
        stopReplay();
    }

    m_replayFile = new QFile(filePath);
    if (!m_replayFile->open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit logError("无法打开回放文件: " + filePath);
        delete m_replayFile;
        m_replayFile = nullptr;
        return false;
    }

    m_replayStream = new QTextStream(m_replayFile);

    // 读取表头行
    if (!m_replayStream->readLine().isEmpty()) {
        // 统计数据行数
        qint64 pos = m_replayFile->pos();
        m_replayTotalRows = 0;
        while (!m_replayStream->atEnd()) {
            m_replayStream->readLine();
            m_replayTotalRows++;
        }
        // 回到数据区开始位置
        m_replayFile->seek(pos);
    }

    m_replayCurrentRow = 0;
    m_isReplaying = true;
    m_isPaused = false;

    // 设置定时器间隔（根据回放速度调整）
    updateReplayInterval();

    m_replayTimer->start();
    qDebug() << "回放开始:" << filePath
             << "总行数:" << m_replayTotalRows
             << "速度:" << m_replaySpeed << "x";

    return true;
}

// 停止回放
void DataLogger::stopReplay()
{
    if (!m_isReplaying) {
        return;
    }

    m_replayTimer->stop();
    m_isReplaying = false;
    m_isPaused = false;

    if (m_replayStream) {
        delete m_replayStream;
        m_replayStream = nullptr;
    }

    if (m_replayFile) {
        m_replayFile->close();
        delete m_replayFile;
        m_replayFile = nullptr;
    }

    qDebug() << "回放停止";
    emit replayFinished();
}

// 暂停回放
void DataLogger::pauseReplay()
{
    if (m_isReplaying && !m_isPaused) {
        m_replayTimer->stop();
        m_isPaused = true;
    }
}

// 恢复回放
void DataLogger::resumeReplay()
{
    if (m_isReplaying && m_isPaused) {
        m_isPaused = false;
        m_replayTimer->start();
    }
}

// 是否正在回放
bool DataLogger::isReplaying() const
{
    return m_isReplaying;
}

// 设置回放速度
void DataLogger::setReplaySpeed(qreal speed)
{
    m_replaySpeed = qBound(0.5, speed, 10.0);
    if (m_isReplaying && !m_isPaused) {
        updateReplayInterval();
    }
}

// 回放速度
qreal DataLogger::replaySpeed() const
{
    return m_replaySpeed;
}

// 当前日志文件路径
QString DataLogger::currentLogFilePath() const
{
    return m_currentLogFilePath;
}

// 获取日志文件列表
QStringList DataLogger::logFiles() const
{
    QDir dir(m_logDirectory);
    return dir.entryList(QStringList() << "sensor_data_*.csv",
                         QDir::Files, QDir::Name);
}

// 预览文件
QList<SensorData> DataLogger::previewFile(const QString &filePath, int maxRows)
{
    QList<SensorData> result;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return result;
    }

    QTextStream stream(&file);

    // 跳过表头
    stream.readLine();

    int count = 0;
    while (!stream.atEnd() && count < maxRows) {
        QString line = stream.readLine().trimmed();
        if (line.isEmpty()) {
            continue;
        }

        QStringList fields = line.split(',');
        if (fields.size() >= 6) {
            SensorData data;
            data.timestamp = fields[0].toUInt();
            data.temperature = fields[2].toDouble();
            data.humidity = fields[3].toDouble();
            data.light = fields[4].toDouble();
            data.pressure = fields[5].toDouble();
            result.append(data);
            count++;
        }
    }

    file.close();
    return result;
}

// 更新回放定时器间隔
void DataLogger::updateReplayInterval()
{
    // 基础间隔 50ms，根据速度调整
    int interval = static_cast<int>(50.0 / m_replaySpeed);
    interval = qMax(5, qMin(100, interval));  // 限制范围 5~100ms
    m_replayTimer->setInterval(interval);
}

// 回放下一行
void DataLogger::replayNextRow()
{
    if (!m_replayStream || m_replayStream->atEnd()) {
        stopReplay();
        return;
    }

    QString line = m_replayStream->readLine().trimmed();
    if (line.isEmpty()) {
        m_replayCurrentRow++;
        return;
    }

    QStringList fields = line.split(',');
    if (fields.size() >= 6) {
        SensorData data;
        data.timestamp = fields[0].toUInt();
        data.temperature = fields[2].toDouble();
        data.humidity = fields[3].toDouble();
        data.light = fields[4].toDouble();
        data.pressure = fields[5].toDouble();

        emit replayData(data);
    }

    m_replayCurrentRow++;
    emit replayProgress(m_replayCurrentRow, m_replayTotalRows);
}
