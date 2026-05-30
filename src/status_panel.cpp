/**
 * @file status_panel.cpp
 * @brief 状态面板实现 - 温度/湿度/光照/气压卡片、颜色指示
 */

#include "status_panel.h"

#include <QPainter>

// 构造函数
StatusPanel::StatusPanel(QWidget *parent)
    : QWidget(parent)
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(4, 4, 4, 4);
    m_mainLayout->setSpacing(6);

    // ---- 顶部状态栏 ----
    m_statusBarLayout = new QHBoxLayout();
    m_statusBarLayout->setSpacing(20);

    // 连接状态
    QLabel *connTitleLabel = new QLabel("连接状态:");
    connTitleLabel->setStyleSheet("color: #a6adc8; font-weight: bold;");

    m_connectionIndicator = new QLabel("●");
    m_connectionIndicator->setFixedSize(16, 16);
    m_connectionIndicator->setStyleSheet(
        "color: #f38ba8; font-size: 14px; font-weight: bold;");

    m_connectionStatusLabel = new QLabel("未连接");
    m_connectionStatusLabel->setStyleSheet("color: #f38ba8; font-weight: bold;");

    m_statusBarLayout->addWidget(connTitleLabel);
    m_statusBarLayout->addWidget(m_connectionIndicator);
    m_statusBarLayout->addWidget(m_connectionStatusLabel);
    m_statusBarLayout->addSpacing(30);

    // 记录状态
    QLabel *logTitleLabel = new QLabel("记录状态:");
    logTitleLabel->setStyleSheet("color: #a6adc8; font-weight: bold;");

    m_loggingIndicator = new QLabel("●");
    m_loggingIndicator->setFixedSize(16, 16);
    m_loggingIndicator->setStyleSheet(
        "color: #585b70; font-size: 14px; font-weight: bold;");

    m_loggingStatusLabel = new QLabel("未记录");
    m_loggingStatusLabel->setStyleSheet("color: #585b70; font-weight: bold;");

    m_statusBarLayout->addWidget(logTitleLabel);
    m_statusBarLayout->addWidget(m_loggingIndicator);
    m_statusBarLayout->addWidget(m_loggingStatusLabel);
    m_statusBarLayout->addStretch();

    m_mainLayout->addLayout(m_statusBarLayout);

    // ---- 传感器卡片区域 ----
    m_cardsLayout = new QGridLayout();
    m_cardsLayout->setSpacing(8);

    // 创建 4 个传感器卡片
    // 温度卡片
    m_cardsLayout->addWidget(createCard("温度", "°C", QColor(238, 130, 70)), 0, 0);
    // 湿度卡片
    m_cardsLayout->addWidget(createCard("湿度", "%RH", QColor(70, 150, 238)), 0, 1);
    // 光照卡片
    m_cardsLayout->addWidget(createCard("光照", "Lux", QColor(245, 224, 80)), 0, 2);
    // 气压卡片
    m_cardsLayout->addWidget(createCard("气压", "hPa", QColor(166, 227, 161)), 0, 3);

    m_mainLayout->addLayout(m_cardsLayout);
    m_mainLayout->addStretch();
}

// 析构函数
StatusPanel::~StatusPanel()
{
}

// 创建卡片组件
QFrame *StatusPanel::createCard(const QString &title, const QString &unit,
                                const QColor &indicatorColor)
{
    QFrame *frame = new QFrame(this);
    frame->setObjectName("statusCard");
    frame->setStyleSheet(
        "QFrame#statusCard {"
        "  background-color: #1e1e2e;"
        "  border: 1px solid #45475a;"
        "  border-radius: 8px;"
        "  padding: 8px;"
        "}");

    QVBoxLayout *cardLayout = new QVBoxLayout(frame);
    cardLayout->setContentsMargins(12, 8, 12, 8);
    cardLayout->setSpacing(4);

    // 标题行（标题 + 指示灯）
    QHBoxLayout *titleLayout = new QHBoxLayout();
    titleLayout->setSpacing(6);

    QLabel *titleLabel = new QLabel(title);
    titleLabel->setStyleSheet(
        QString("color: #cdd6f4; font-size: 13px; font-weight: bold;"
                " border: none; background: transparent;"));

    QLabel *statusIndicator = new QLabel("●");
    statusIndicator->setFixedSize(10, 10);
    statusIndicator->setStyleSheet(
        QString("color: %1; font-size: 10px; font-weight: bold;"
                " border: none; background: transparent;")
        .arg(indicatorColor.name()));

    titleLayout->addWidget(statusIndicator);
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();
    cardLayout->addLayout(titleLayout);

    // 数值显示
    QLabel *valueLabel = new QLabel("--");
    valueLabel->setObjectName("valueLabel");
    valueLabel->setStyleSheet(
        "color: #cdd6f4; font-size: 22px; font-weight: bold;"
        " font-family: 'Consolas', 'Courier New';"
        " border: none; background: transparent;");
    cardLayout->addWidget(valueLabel);

    // 单位标签
    QLabel *unitLabel = new QLabel(unit);
    unitLabel->setStyleSheet(
        "color: #6c7086; font-size: 10px;"
        " border: none; background: transparent;");
    cardLayout->addWidget(unitLabel);

    // 存储卡片信息
    CardInfo info;
    info.frame = frame;
    info.titleLabel = titleLabel;
    info.valueLabel = valueLabel;
    info.unitLabel = unitLabel;
    info.statusIndicator = statusIndicator;
    info.sensorName = title;
    info.currentValue = 0.0;
    m_cards.append(info);

    return frame;
}

// 更新传感器值
void StatusPanel::updateSensorValue(const QString &sensor, qreal value)
{
    for (int i = 0; i < m_cards.size(); i++) {
        if (m_cards[i].sensorName == sensor) {
            updateCardValue(i, value);
            break;
        }
    }
}

// 更新连接状态
void StatusPanel::setConnectionStatus(bool connected)
{
    if (connected) {
        m_connectionIndicator->setStyleSheet(
            "color: #a6e3a1; font-size: 14px; font-weight: bold;"
            " border: none; background: transparent;");
        m_connectionStatusLabel->setText("已连接");
        m_connectionStatusLabel->setStyleSheet("color: #a6e3a1; font-weight: bold;"
                                               " border: none; background: transparent;");
    } else {
        m_connectionIndicator->setStyleSheet(
            "color: #f38ba8; font-size: 14px; font-weight: bold;"
            " border: none; background: transparent;");
        m_connectionStatusLabel->setText("未连接");
        m_connectionStatusLabel->setStyleSheet("color: #f38ba8; font-weight: bold;"
                                               " border: none; background: transparent;");
    }
}

// 更新数据记录状态
void StatusPanel::setLoggingStatus(bool logging)
{
    if (logging) {
        m_loggingIndicator->setStyleSheet(
            "color: #a6e3a1; font-size: 14px; font-weight: bold;"
            " border: none; background: transparent;");
        m_loggingStatusLabel->setText("记录中");
        m_loggingStatusLabel->setStyleSheet("color: #a6e3a1; font-weight: bold;"
                                              " border: none; background: transparent;");
    } else {
        m_loggingIndicator->setStyleSheet(
            "color: #585b70; font-size: 14px; font-weight: bold;"
            " border: none; background: transparent;");
        m_loggingStatusLabel->setText("未记录");
        m_loggingStatusLabel->setStyleSheet("color: #585b70; font-weight: bold;"
                                              " border: none; background: transparent;");
    }
}

// 重置所有显示值
void StatusPanel::resetValues()
{
    for (int i = 0; i < m_cards.size(); i++) {
        updateCardValue(i, 0.0);
        m_cards[i].valueLabel->setText("--");
    }
}

// 更新卡片数值
void StatusPanel::updateCardValue(int index, qreal value)
{
    if (index < 0 || index >= m_cards.size()) {
        return;
    }

    CardInfo &card = m_cards[index];
    card.currentValue = value;

    // 根据值确定小数位数
    int decimals = 1;
    if (card.sensorName == "光照") {
        decimals = 0;
    }

    card.valueLabel->setText(QString::number(value, 'f', decimals));

    // 根据值变化指示灯颜色
    updateCardColor(index, card.statusIndicator->palette().color(QPalette::WindowText));
}

// 更新卡片颜色指示
void StatusPanel::updateCardColor(int index, const QColor &color)
{
    if (index < 0 || index >= m_cards.size()) {
        return;
    }

    m_cards[index].statusIndicator->setStyleSheet(
        QString("color: %1; font-size: 10px; font-weight: bold;"
                " border: none; background: transparent;")
        .arg(color.name()));
}
