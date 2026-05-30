#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMenu>
#include <QToolBar>
#include <QAction>
#include <QLabel>
#include <QTimer>

#include "serial_port_manager.h"
#include "data_parser.h"
#include "gauge_widget.h"
#include "wave_chart_widget.h"
#include "status_panel.h"
#include "data_logger.h"

// 传感器数据结构
struct SensorData {
    float temperature;    // 温度 °C
    float humidity;       // 湿度 %RH
    float light;          // 光照 Lux
    float pressure;       // 气压 hPa
    quint32 timestamp;    // 时间戳 ms
};

/**
 * @brief 主窗口类 - 应用程序主界面
 *
 * 包含菜单栏、工具栏、仪表盘、波形图、状态面板等组件，
 * 负责整体布局和信号槽连接协调。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 串口相关槽函数
    void onConnectDevice();
    void onDisconnectDevice();
    void onConnectionChanged(bool connected);
    void onDataReceived(const QByteArray &data);
    void onSensorDataParsed(const SensorData &data);
    void onParseError(const QString &error);

    // 数据记录相关槽函数
    void onToggleLogging();
    void onReplayFile();
    void onStopReplay();

    // 工具栏操作
    void onClearWaveform();
    void onAbout();

private:
    // 初始化方法
    void initUI();
    void initMenuBar();
    void initToolBar();
    void initStatusBar();
    void initCentralWidget();
    void initConnections();
    void loadStyleSheet();

    // UI 组件
    QLabel *m_connectionLabel;         // 连接状态标签
    QLabel *m_dataRateLabel;           // 数据速率标签
    QLabel *m_logStatusLabel;          // 记录状态标签

    // 菜单栏动作
    QAction *m_connectAction;          // 连接动作
    QAction *m_disconnectAction;        // 断开动作
    QAction *m_recordAction;           // 记录动作
    QAction *m_replayAction;           // 回放动作
    QAction *m_stopReplayAction;       // 停止回放动作
    QAction *m_clearWaveAction;        // 清除波形动作
    QAction *m_exitAction;             // 退出动作

    // 核心模块
    SerialPortManager *m_serialManager;    // 串口管理器
    DataParser *m_dataParser;              // 数据解析器
    DataLogger *m_dataLogger;              // 数据记录器

    // 自定义控件
    GaugeWidget *m_tempGauge;              // 温度仪表盘
    GaugeWidget *m_humiGauge;              // 湿度仪表盘
    GaugeWidget *m_lightGauge;             // 光照仪表盘
    GaugeWidget *m_pressGauge;            // 气压仪表盘
    WaveChartWidget *m_waveChart;          // 波形图
    StatusPanel *m_statusPanel;            // 状态面板

    // 状态变量
    bool m_isConnected;                    // 连接状态
    bool m_isLogging;                      // 记录状态
    bool m_isReplaying;                    // 回放状态
    int m_dataCount;                       // 数据计数（用于计算速率）
    QTimer *m_rateTimer;                   // 速率计算定时器
};

#endif // MAINWINDOW_H
