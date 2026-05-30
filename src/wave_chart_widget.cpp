/**
 * @file wave_chart_widget.cpp
 * @brief 波形图控件实现 - 多通道、网格线、自动Y轴缩放、滚动显示
 */

#include "wave_chart_widget.h"

#include <QPainter>
#include <QPaintEvent>
#include <QtMath>
#include <QDebug>

// 构造函数
WaveChartWidget::WaveChartWidget(QWidget *parent)
    : QWidget(parent)
    , m_displayPoints(kDefaultDisplayPoints)
    , m_maxChannels(8)
{
    setMinimumHeight(200);

    // 初始化默认 4 个通道配置
    m_channelConfigs[0] = {"温度", QColor(238, 130, 70), -40.0, 85.0, true};
    m_channelConfigs[1] = {"湿度", QColor(70, 150, 238), 0.0, 100.0, true};
    m_channelConfigs[2] = {"光照", QColor(245, 224, 80), 0.0, 1000.0, true};
    m_channelConfigs[3] = {"气压", QColor(166, 227, 161), 900.0, 1100.0, true};

    for (int i = 0; i < 4; i++) {
        m_channelData[i] = QVector<qreal>();
    }
}

// 析构函数
WaveChartWidget::~WaveChartWidget()
{
}

// 添加数据点到指定通道
void WaveChartWidget::addData(int channelId, qreal value)
{
    if (!m_channelConfigs.contains(channelId)) {
        return;
    }

    m_channelData[channelId].append(value);

    // 限制数据点数量
    int maxPoints = m_displayPoints * 2;  // 保留更多用于缩放时显示
    while (m_channelData[channelId].size() > maxPoints) {
        m_channelData[channelId].removeFirst();
    }

    // 自动 Y 轴缩放
    autoScaleY(channelId);

    update();
}

// 设置通道配置
void WaveChartWidget::setChannelConfig(int channelId, const ChannelConfig &config)
{
    m_channelConfigs[channelId] = config;
    if (!m_channelData.contains(channelId)) {
        m_channelData[channelId] = QVector<qreal>();
    }
    update();
}

// 设置显示数据点数
void WaveChartWidget::setDisplayPoints(int count)
{
    m_displayPoints = qBound(50, count, 2000);
    update();
}

// 清除所有通道数据
void WaveChartWidget::clearAllData()
{
    for (auto it = m_channelData.begin(); it != m_channelData.end(); ++it) {
        it.value().clear();
    }
    update();
}

// 清除指定通道数据
void WaveChartWidget::clearChannelData(int channelId)
{
    if (m_channelData.contains(channelId)) {
        m_channelData[channelId].clear();
        update();
    }
}

// 设置通道可见性
void WaveChartWidget::setChannelVisible(int channelId, bool visible)
{
    if (m_channelConfigs.contains(channelId)) {
        m_channelConfigs[channelId].visible = visible;
        update();
    }
}

// 获取通道名称列表
QStringList WaveChartWidget::channelNames() const
{
    QStringList names;
    for (auto it = m_channelConfigs.begin(); it != m_channelConfigs.end(); ++it) {
        names << it.value().name;
    }
    return names;
}

// 绘制事件
void WaveChartWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    // 计算绘图区域
    m_plotArea = QRectF(kMarginLeft, kMarginTop,
                        width() - kMarginLeft - kMarginRight,
                        height() - kMarginTop - kMarginBottom);

    if (m_plotArea.width() <= 0 || m_plotArea.height() <= 0) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    drawBackground(&painter);
    drawGrid(&painter);
    drawAxes(&painter);
    drawChannelData(&painter);
    drawLegend(&painter);
}

// 绘制背景
void WaveChartWidget::drawBackground(QPainter *painter)
{
    painter->fillRect(rect(), QColor(24, 24, 37));

    // 绘图区域背景
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(30, 30, 46));
    painter->drawRect(m_plotArea);

    // 绘图区域边框
    QPen borderPen(QColor(69, 71, 90), 1);
    painter->setPen(borderPen);
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(m_plotArea);
}

// 绘制网格线
void WaveChartWidget::drawGrid(QPainter *painter)
{
    QPen gridPen(QColor(49, 50, 68), 1, Qt::DotLine);
    painter->setPen(gridPen);

    // 水平网格线（5 条）
    for (int i = 0; i <= 4; i++) {
        qreal y = m_plotArea.top() + m_plotArea.height() * i / 4.0;
        painter->drawLine(QPointF(m_plotArea.left(), y),
                           QPointF(m_plotArea.right(), y));
    }

    // 垂直网格线（10 条）
    for (int i = 0; i <= 10; i++) {
        qreal x = m_plotArea.left() + m_plotArea.width() * i / 10.0;
        painter->drawLine(QPointF(x, m_plotArea.top()),
                           QPointF(x, m_plotArea.bottom()));
    }
}

// 绘制坐标轴标签
void WaveChartWidget::drawAxes(QPainter *painter)
{
    QFont labelFont("Consolas", 8);
    painter->setFont(labelFont);
    painter->setPen(QColor(127, 132, 156));

    // Y 轴标签（使用第一个可见通道的范围）
    ChannelConfig *firstVisible = nullptr;
    for (auto it = m_channelConfigs.begin(); it != m_channelConfigs.end(); ++it) {
        if (it.value().visible) {
            firstVisible = &it.value();
            break;
        }
    }

    if (firstVisible) {
        for (int i = 0; i <= 4; i++) {
            qreal y = m_plotArea.bottom() - m_plotArea.height() * i / 4.0;
            qreal value = firstVisible->minRange +
                          (firstVisible->maxRange - firstVisible->minRange) * i / 4.0;

            QRectF textRect(0, y - 10, kMarginLeft - 5, 20);
            painter->drawText(textRect, Qt::AlignRight | Qt::AlignVCenter,
                              QString::number(value, 'f', 1));
        }
    }

    // X 轴标签
    painter->setPen(QColor(127, 132, 156));
    for (int i = 0; i <= 5; i++) {
        qreal x = m_plotArea.left() + m_plotArea.width() * i / 5.0;
        QString label = QString::number(m_displayPoints * i / 5);
        QRectF textRect(x - 20, m_plotArea.bottom() + 5, 40, 20);
        painter->drawText(textRect, Qt::AlignCenter, label);
    }
}

// 绘制通道数据
void WaveChartWidget::drawChannelData(QPainter *painter)
{
    for (auto it = m_channelConfigs.begin(); it != m_channelConfigs.end(); ++it) {
        int channelId = it.key();
        const ChannelConfig &config = it.value();

        if (!config.visible || !m_channelData.contains(channelId)) {
            continue;
        }

        const QVector<qreal> &data = m_channelData[channelId];
        if (data.isEmpty()) {
            continue;
        }

        // 获取显示范围内的数据点
        int startIndex = qMax(0, data.size() - m_displayPoints);
        int count = data.size() - startIndex;

        if (count < 2) {
            continue;
        }

        // 构建 QPainterPath
        QPainterPath path;
        qreal xStep = m_plotArea.width() / (m_displayPoints - 1);
        qreal yRange = config.maxRange - config.minRange;

        if (yRange <= 0) {
            yRange = 1.0;
        }

        for (int i = 0; i < count; i++) {
            qreal x = m_plotArea.left() + (m_displayPoints - count + i) * xStep;
            qreal normalizedValue = (data[startIndex + i] - config.minRange) / yRange;
            normalizedValue = qBound(0.0, normalizedValue, 1.0);
            qreal y = m_plotArea.bottom() - normalizedValue * m_plotArea.height();

            if (i == 0) {
                path.moveTo(x, y);
            } else {
                path.lineTo(x, y);
            }
        }

        // 绘制数据线
        QPen dataPen(config.color, 2);
        dataPen.setJoinStyle(Qt::RoundJoin);
        dataPen.setCapStyle(Qt::RoundCap);
        painter->setPen(dataPen);
        painter->drawPath(path);

        // 绘制最新数据点指示器
        if (count > 0) {
            qreal lastX = m_plotArea.left() + (m_displayPoints - 1) * xStep;
            qreal lastNorm = (data.last() - config.minRange) / yRange;
            lastNorm = qBound(0.0, lastNorm, 1.0);
            qreal lastY = m_plotArea.bottom() - lastNorm * m_plotArea.height();

            // 发光效果
            QRadialGradient glow(lastX, lastY, 8);
            glow.setColorAt(0, config.color);
            glow.setColorAt(1, QColor(config.color.red(), config.color.green(),
                                       config.color.blue(), 0));
            painter->setPen(Qt::NoPen);
            painter->setBrush(glow);
            painter->drawEllipse(QPointF(lastX, lastY), 8, 8);

            // 实心点
            painter->setBrush(config.color);
            painter->drawEllipse(QPointF(lastX, lastY), 3, 3);
        }
    }
}

// 绘制图例
void WaveChartWidget::drawLegend(QPainter *painter)
{
    QFont legendFont("Microsoft YaHei", 9);
    painter->setFont(legendFont);

    qreal legendX = m_plotArea.right() - 300;
    qreal legendY = m_plotArea.top() + 8;

    qreal x = legendX;
    for (auto it = m_channelConfigs.begin(); it != m_channelConfigs.end(); ++it) {
        const ChannelConfig &config = it.value();
        if (!config.visible) {
            continue;
        }

        // 图例色块
        painter->setPen(Qt::NoPen);
        painter->setBrush(config.color);
        painter->drawRect(x, legendY, 12, 12);

        // 图例文字
        painter->setPen(QColor(205, 214, 244));
        QRectF textRect(x + 16, legendY - 2, 60, 16);
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, config.name);

        x += 75;
    }
}

// 自动 Y 轴缩放
void WaveChartWidget::autoScaleY(int channelId)
{
    if (!m_channelConfigs.contains(channelId) || !m_channelData.contains(channelId)) {
        return;
    }

    const QVector<qreal> &data = m_channelData[channelId];
    if (data.size() < 10) {
        return;
    }

    // 取最近数据点中的最小值和最大值
    int recentCount = qMin(data.size(), m_displayPoints);
    qreal minVal = data[data.size() - recentCount];
    qreal maxVal = minVal;

    for (int i = data.size() - recentCount; i < data.size(); i++) {
        minVal = qMin(minVal, data[i]);
        maxVal = qMax(maxVal, data[i]);
    }

    // 扩展范围 10%
    qreal range = maxVal - minVal;
    if (range < 1.0) {
        range = 1.0;
    }
    qreal margin = range * 0.1;

    m_channelConfigs[channelId].minRange = minVal - margin;
    m_channelConfigs[channelId].maxRange = maxVal + margin;
}
