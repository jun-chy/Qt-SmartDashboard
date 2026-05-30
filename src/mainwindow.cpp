/**
 * @file mainwindow.cpp
 * @brief 主窗口实现 - 菜单栏、工具栏、布局、信号槽连接
 */

#include "mainwindow.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QDateTime>

// 构造函数
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_isConnected(false)
    , m_isLogging(false)
    , m_isReplaying(false)
    , m_dataCount(0)
{
    // 初始化核心模块
    m_serialManager = new SerialPortManager(this);
    m_dataParser = new DataParser(this);
    m_dataLogger = new DataLogger(this);

    // 初始化 UI
    initUI();
    initConnections();

    // 速率计算定时器
    m_rateTimer = new QTimer(this);
    m_rateTimer->setInterval(1000);
    connect(m_rateTimer, &QTimer::timeout, this, [this]() {
        m_dataRateLabel->setText(QString("速率: %1 帧/秒").arg(m_dataCount));
        m_dataCount = 0;
    });
    m_rateTimer->start();

    // 默认日志目录
    m_dataLogger->setLogDirectory("logs");
}

// 析构函数
MainWindow::~MainWindow()
{
    if (m_isConnected) {
        m_serialManager->closePort();
    }
    if (m_isLogging) {
        m_dataLogger->stopLogging();
    }
}

// 初始化整体 UI
void MainWindow::initUI()
{
    initMenuBar();
    initToolBar();
    initStatusBar();
    initCentralWidget();
}

// 初始化菜单栏
void MainWindow::initMenuBar()
{
    // 文件菜单
    QMenu *fileMenu = menuBar()->addMenu("文件(&F)");
    m_replayAction = fileMenu->addAction("打开回放文件(&O)...");
    m_replayAction->setShortcut(QKeySequence::Open);
    m_stopReplayAction = fileMenu->addAction("停止回放(&S)");
    m_stopReplayAction->setEnabled(false);
    fileMenu->addSeparator();
    m_exitAction = fileMenu->addAction("退出(&Q)");
    m_exitAction->setShortcut(QKeySequence::Quit);

    // 设置菜单
    QMenu *settingMenu = menuBar()->addMenu("设置(&S)");
    // 此处可扩展串口配置对话框

    // 工具菜单
    QMenu *toolMenu = menuBar()->addMenu("工具(&T)");
    m_recordAction = toolMenu->addAction("开始记录(&R)");
    m_recordAction->setShortcut("F6");
    m_clearWaveAction = toolMenu->addAction("清除波形(&C)");
    m_clearWaveAction->setShortcut("F7");

    // 帮助菜单
    QMenu *helpMenu = menuBar()->addMenu("帮助(&H)");
    QAction *aboutAction = helpMenu->addAction("关于(&A)");
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
}

// 初始化工具栏
void MainWindow::initToolBar()
{
    QToolBar *toolBar = addToolBar("主工具栏");
    toolBar->setMovable(false);
    toolBar->setIconSize(QSize(24, 24));

    m_connectAction = toolBar->addAction("连接");
    m_connectAction->setToolTip("连接串口设备 (F5)");
    m_connectAction->setShortcut("F5");

    m_disconnectAction = toolBar->addAction("断开");
    m_disconnectAction->setEnabled(false);
    m_disconnectAction->setToolTip("断开串口连接");

    toolBar->addSeparator();

    m_recordAction->setToolTip("开始/停止数据记录 (F6)");
}

// 初始化状态栏
void MainWindow::initStatusBar()
{
    // 连接状态标签
    m_connectionLabel = new QLabel("未连接");
    m_connectionLabel->setStyleSheet("color: #f38ba8; font-weight: bold; padding: 0 10px;");

    // 数据速率标签
    m_dataRateLabel = new QLabel("速率: 0 帧/秒");
    m_dataRateLabel->setStyleSheet("color: #a6adc8; padding: 0 10px;");

    // 记录状态标签
    m_logStatusLabel = new QLabel("未记录");
    m_logStatusLabel->setStyleSheet("color: #a6adc8; padding: 0 10px;");

    statusBar()->addWidget(m_connectionLabel);
    statusBar()->addWidget(m_dataRateLabel);
    statusBar()->addPermanentWidget(m_logStatusLabel);
}

// 初始化中央部件
void MainWindow::initCentralWidget()
{
    // 中央容器
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);

    // ---- 上部：仪表盘区域 ----
    QHBoxLayout *gaugeLayout = new QHBoxLayout();

    // 温度仪表盘
    m_tempGauge = new GaugeWidget(this);
    m_tempGauge->setTitle("温度");
    m_tempGauge->setUnit("°C");
    m_tempGauge->setRange(-40.0, 85.0);
    m_tempGauge->setPrimaryColor(QColor(238, 130, 70));  // 橙色

    // 湿度仪表盘
    m_humiGauge = new GaugeWidget(this);
    m_humiGauge->setTitle("湿度");
    m_humiGauge->setUnit("%RH");
    m_humiGauge->setRange(0.0, 100.0);
    m_humiGauge->setPrimaryColor(QColor(70, 150, 238));  // 蓝色

    // 光照仪表盘
    m_lightGauge = new GaugeWidget(this);
    m_lightGauge->setTitle("光照");
    m_lightGauge->setUnit("Lux");
    m_lightGauge->setRange(0.0, 65535.0);
    m_lightGauge->setPrimaryColor(QColor(245, 224, 80));  // 黄色

    // 气压仪表盘
    m_pressGauge = new GaugeWidget(this);
    m_pressGauge->setTitle("气压");
    m_pressGauge->setUnit("hPa");
    m_pressGauge->setRange(300.0, 1100.0);
    m_pressGauge->setPrimaryColor(QColor(166, 227, 161)); // 绿色

    gaugeLayout->addWidget(m_tempGauge);
    gaugeLayout->addWidget(m_humiGauge);
    gaugeLayout->addWidget(m_lightGauge);
    gaugeLayout->addWidget(m_pressGauge);

    mainLayout->addLayout(gaugeLayout, 3);

    // ---- 中部：波形图 ----
    QGroupBox *waveGroup = new QGroupBox("实时波形");
    QVBoxLayout *waveLayout = new QVBoxLayout(waveGroup);

    m_waveChart = new WaveChartWidget(this);

    // 配置 4 个通道
    WaveChartWidget::ChannelConfig tempConfig = {"温度", QColor(238, 130, 70), -40.0, 85.0, true};
    WaveChartWidget::ChannelConfig humiConfig = {"湿度", QColor(70, 150, 238), 0.0, 100.0, true};
    WaveChartWidget::ChannelConfig lightConfig = {"光照", QColor(245, 224, 80), 0.0, 1000.0, true};
    WaveChartWidget::ChannelConfig pressConfig = {"气压", QColor(166, 227, 161), 900.0, 1100.0, true};

    m_waveChart->setChannelConfig(0, tempConfig);
    m_waveChart->setChannelConfig(1, humiConfig);
    m_waveChart->setChannelConfig(2, lightConfig);
    m_waveChart->setChannelConfig(3, pressConfig);
    m_waveChart->setDisplayPoints(200);

    waveLayout->addWidget(m_waveChart);
    mainLayout->addLayout(waveLayout, 4);

    // ---- 下部：状态面板 ----
    m_statusPanel = new StatusPanel(this);
    mainLayout->addWidget(m_statusPanel, 2);
}

// 初始化信号槽连接
void MainWindow::initConnections()
{
    // 串口管理器信号
    connect(m_serialManager, &SerialPortManager::connectionChanged,
            this, &MainWindow::onConnectionChanged);
    connect(m_serialManager, &SerialPortManager::dataReceived,
            this, &MainWindow::onDataReceived);
    connect(m_serialManager, &SerialPortManager::errorOccurred,
            this, [this](const QString &error) {
        statusBar()->showMessage("串口错误: " + error, 3000);
    });

    // 数据解析器信号
    connect(m_dataParser, &DataParser::sensorDataParsed,
            this, &MainWindow::onSensorDataParsed);
    connect(m_dataParser, &DataParser::parseError,
            this, &MainWindow::onParseError);

    // 工具栏动作
    connect(m_connectAction, &QAction::triggered, this, &MainWindow::onConnectDevice);
    connect(m_disconnectAction, &QAction::triggered, this, &MainWindow::onDisconnectDevice);
    connect(m_recordAction, &QAction::triggered, this, &MainWindow::onToggleLogging);
    connect(m_replayAction, &QAction::triggered, this, &MainWindow::onReplayFile);
    connect(m_stopReplayAction, &QAction::triggered, this, &MainWindow::onStopReplay);
    connect(m_clearWaveAction, &QAction::triggered, this, &MainWindow::onClearWaveform);
    connect(m_exitAction, &QAction::triggered, this, &QMainWindow::close);

    // 数据记录器信号
    connect(m_dataLogger, &DataLogger::replayData,
            this, &MainWindow::onSensorDataParsed);
    connect(m_dataLogger, &DataLogger::replayFinished, this, [this]() {
        m_isReplaying = false;
        m_stopReplayAction->setEnabled(false);
        statusBar()->showMessage("回放完成", 3000);
    });
    connect(m_dataLogger, &DataLogger::loggingChanged, this, [this](bool logging) {
        m_isLogging = logging;
        if (logging) {
            m_recordAction->setText("停止记录(&R)");
            m_logStatusLabel->setText("记录中");
            m_logStatusLabel->setStyleSheet("color: #a6e3a1; font-weight: bold; padding: 0 10px;");
        } else {
            m_recordAction->setText("开始记录(&R)");
            m_logStatusLabel->setText("未记录");
            m_logStatusLabel->setStyleSheet("color: #a6adc8; padding: 0 10px;");
        }
    });
}

// 加载样式表
void MainWindow::loadStyleSheet()
{
    // 样式表已在 main.cpp 中加载
}

// ---- 槽函数实现 ----

// 连接设备
void MainWindow::onConnectDevice()
{
    if (m_isConnected) {
        return;
    }

    // 获取默认配置
    SerialPortManager::PortConfig config = m_serialManager->defaultConfig();

    // 自动查找可用端口
    QStringList ports = m_serialManager->availablePorts();
    if (ports.isEmpty()) {
        QMessageBox::warning(this, "警告", "未检测到可用串口，请检查设备连接。");
        return;
    }

    // 使用第一个可用端口
    config.portName = ports.first();
    config.baudRate = 115200;

    if (m_serialManager->openPort(config)) {
        statusBar()->showMessage(QString("正在连接 %1 ...").arg(config.portName), 2000);
    } else {
        QMessageBox::critical(this, "错误",
            QString("无法打开串口 %1\n错误: %2").arg(config.portName).arg(m_serialManager->lastError()));
    }
}

// 断开设备
void MainWindow::onDisconnectDevice()
{
    m_serialManager->closePort();
    m_dataParser->reset();
}

// 连接状态变化
void MainWindow::onConnectionChanged(bool connected)
{
    m_isConnected = connected;
    m_connectAction->setEnabled(!connected);
    m_disconnectAction->setEnabled(connected);

    if (connected) {
        m_connectionLabel->setText("已连接");
        m_connectionLabel->setStyleSheet("color: #a6e3a1; font-weight: bold; padding: 0 10px;");
        m_statusPanel->setConnectionStatus(true);
        statusBar()->showMessage("设备已连接", 3000);
    } else {
        m_connectionLabel->setText("未连接");
        m_connectionLabel->setStyleSheet("color: #f38ba8; font-weight: bold; padding: 0 10px;");
        m_statusPanel->setConnectionStatus(false);
        m_dataCount = 0;
        statusBar()->showMessage("设备已断开", 3000);
    }
}

// 接收原始数据
void MainWindow::onDataReceived(const QByteArray &data)
{
    // 将数据传递给解析器
    m_dataParser->feedData(data);
}

// 传感器数据解析完成
void MainWindow::onSensorDataParsed(const SensorData &data)
{
    // 更新数据计数
    m_dataCount++;

    // 更新仪表盘
    m_tempGauge->setValue(data.temperature);
    m_humiGauge->setValue(data.humidity);
    m_lightGauge->setValue(data.light);
    m_pressGauge->setValue(data.pressure);

    // 更新波形图
    m_waveChart->addData(0, data.temperature);
    m_waveChart->addData(1, data.humidity);
    m_waveChart->addData(2, data.light);
    m_waveChart->addData(3, data.pressure);

    // 更新状态面板
    m_statusPanel->updateSensorValue("温度", data.temperature);
    m_statusPanel->updateSensorValue("湿度", data.humidity);
    m_statusPanel->updateSensorValue("光照", data.light);
    m_statusPanel->updateSensorValue("气压", data.pressure);

    // 记录数据（如果正在记录）
    if (m_isLogging && !m_isReplaying) {
        m_dataLogger->logData(data);
    }
}

// 解析错误
void MainWindow::onParseError(const QString &error)
{
    statusBar()->showMessage("解析错误: " + error, 3000);
}

// 切换数据记录
void MainWindow::onToggleLogging()
{
    if (m_isLogging) {
        m_dataLogger->stopLogging();
    } else {
        if (!m_dataLogger->startLogging()) {
            QMessageBox::warning(this, "警告", "无法创建日志文件，请检查目录权限。");
        }
    }
}

// 回放文件
void MainWindow::onReplayFile()
{
    if (m_isReplaying) {
        m_dataLogger->stopReplay();
    }

    QString filePath = QFileDialog::getOpenFileName(this,
        "选择回放文件", "logs", "CSV 文件 (*.csv);;所有文件 (*)");
    if (!filePath.isEmpty()) {
        if (m_dataLogger->startReplay(filePath)) {
            m_isReplaying = true;
            m_stopReplayAction->setEnabled(true);
            statusBar()->showMessage("回放中: " + filePath, 3000);
        } else {
            QMessageBox::warning(this, "警告", "无法打开回放文件。");
        }
    }
}

// 停止回放
void MainWindow::onStopReplay()
{
    m_dataLogger->stopReplay();
}

// 清除波形数据
void MainWindow::onClearWaveform()
{
    m_waveChart->clearAllData();
    m_dataParser->reset();
    statusBar()->showMessage("波形数据已清除", 2000);
}

// 关于对话框
void MainWindow::onAbout()
{
    QMessageBox::about(this, "关于 Qt-SmartDashboard",
        "<h2>Qt-SmartDashboard v1.0.0</h2>"
        "<p>基于 Qt5 的工控风格智能仪表盘监控系统</p>"
        "<p>支持串口连接 STM32 设备，实时显示传感器数据</p>"
        "<p>功能特性：</p>"
        "<ul>"
        "<li>串口自动扫描与配置</li>"
        "<li>JSON 数据帧解析</li>"
        "<li>自定义仪表盘控件</li>"
        "<li>实时多通道波形图</li>"
        "<li>CSV 数据记录与回放</li>"
        "</ul>"
        "<p>MIT License</p>");
}
