#ifndef DATA_LOGGER_H
#define DATA_LOGGER_H

#include <QObject>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QTimer>
#include <QDir>

#include "mainwindow.h"

/**
 * @brief 数据记录器 - CSV 格式数据保存与回放
 *
 * 按天生成 CSV 文件记录传感器数据，带时间戳。
 * 支持回放控制（播放/暂停/停止/速度调节）。
 *
 * CSV 文件格式：
 * timestamp,datetime,temperature,humidity,light,pressure
 * 123456,2024-01-15 14:30:25,25.3,65.2,450,1013.25
 */
class DataLogger : public QObject
{
    Q_OBJECT

public:
    explicit DataLogger(QObject *parent = nullptr);
    ~DataLogger();

    // 设置日志保存目录
    void setLogDirectory(const QString &dir);

    // 记录控制
    bool startLogging();
    void stopLogging();
    bool isLogging() const;

    // 记录一条数据
    void logData(const SensorData &data);

    // 回放控制
    bool startReplay(const QString &filePath);
    void stopReplay();
    void pauseReplay();
    void resumeReplay();
    bool isReplaying() const;

    // 回放速度（倍速，0.5x ~ 10x）
    void setReplaySpeed(qreal speed);
    qreal replaySpeed() const;

    // 获取当前日志文件路径
    QString currentLogFilePath() const;

    // 获取日志目录下的文件列表
    QStringList logFiles() const;

    // 获取最近 N 条日志数据（用于预览）
    QList<SensorData> previewFile(const QString &filePath, int maxRows = 10);

signals:
    // 回放数据信号
    void replayData(const SensorData &data);

    // 回放完成信号
    void replayFinished();

    // 回放进度信号（已回放行数/总行数）
    void replayProgress(int current, int total);

    // 日志记录状态变化
    void loggingChanged(bool logging);

    // 错误信号
    void logError(const QString &error);

private:
    // 文件操作
    QString generateLogFilePath() const;
    bool ensureLogDirectoryExists();

    // 回放相关
    void replayNextRow();

    // 日志参数
    QString m_logDirectory;        // 日志目录
    QString m_currentLogFilePath;  // 当前日志文件路径
    QFile *m_logFile;              // 当前日志文件
    QTextStream *m_logStream;     // 日志写入流
    bool m_isLogging;             // 是否正在记录
    bool m_headerWritten;          // 是否已写入表头

    // 回放参数
    QFile *m_replayFile;           // 回放文件
    QTextStream *m_replayStream;   // 回放读取流
    QTimer *m_replayTimer;         // 回放定时器
    qreal m_replaySpeed;           // 回放速度
    bool m_isReplaying;            // 是否正在回放
    bool m_isPaused;               // 是否暂停
    int m_replayTotalRows;         // 回放总行数
    int m_replayCurrentRow;        // 当前行号
};

#endif // DATA_LOGGER_H
