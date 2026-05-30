/**
 * @file gauge_widget.cpp
 * @brief 仪表盘控件实现 - 渐变色弧形、刻度线、数值显示、动画过渡
 */

#include "gauge_widget.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>
#include <QDebug>

// 构造函数
GaugeWidget::GaugeWidget(QWidget *parent)
    : QWidget(parent)
    , m_title("仪表")
    , m_unit("")
    , m_minValue(0.0)
    , m_maxValue(100.0)
    , m_value(0.0)
    , m_animatedValue(0.0)
    , m_startAngle(225)
    , m_spanAngle(-270)
    , m_primaryColor(QColor(137, 180, 250))
    , m_decimals(1)
{
    // 设置最小尺寸
    setMinimumSize(200, 200);

    // 创建值变化动画
    m_animation = new QPropertyAnimation(this, "animatedValue");
    m_animation->setDuration(kAnimationDuration);
    m_animation->setEasingCurve(QEasingCurve::OutCubic);
}

// 析构函数
GaugeWidget::~GaugeWidget()
{
}

// 设置标题
void GaugeWidget::setTitle(const QString &title)
{
    m_title = title;
    update();
}

// 设置单位
void GaugeWidget::setUnit(const QString &unit)
{
    m_unit = unit;
    update();
}

// 设置范围
void GaugeWidget::setRange(qreal min, qreal max)
{
    m_minValue = min;
    m_maxValue = max;
    update();
}

// 设置当前值（触发动画过渡）
void GaugeWidget::setValue(qreal value)
{
    // 限制在范围内
    value = qBound(m_minValue, value, m_maxValue);

    if (m_value != value) {
        m_value = value;

        // 启动动画
        m_animation->stop();
        m_animation->setStartValue(m_animatedValue);
        m_animation->setEndValue(value);
        m_animation->start();

        emit valueChanged(value);
    }
}

// 设置弧形角度范围
void GaugeWidget::setAngleRange(int startAngle, int spanAngle)
{
    m_startAngle = startAngle;
    m_spanAngle = spanAngle;
    update();
}

// 设置主颜色
void GaugeWidget::setPrimaryColor(const QColor &color)
{
    m_primaryColor = color;
    update();
}

// 获取当前值
qreal GaugeWidget::value() const
{
    return m_value;
}

// 获取动画值
qreal GaugeWidget::animatedValue() const
{
    return m_animatedValue;
}

// 设置动画值（供 QPropertyAnimation 使用）
void GaugeWidget::setAnimatedValue(qreal value)
{
    m_animatedValue = value;
    update();
}

// 设置小数位数
void GaugeWidget::setDecimals(int decimals)
{
    m_decimals = decimals;
    update();
}

// 绘制事件
void GaugeWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    drawBackground(&painter);
    drawArcBar(&painter);
    drawTicks(&painter);
    drawLabels(&painter);
    drawNeedle(&painter);
    drawValueText(&painter);
    drawTitleText(&painter);
}

// 尺寸变化事件
void GaugeWidget::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event);
    update();
}

// 获取仪表盘绘制区域
QRectF GaugeWidget::gaugeRect() const
{
    qreal side = qMin(width(), height());
    return QRectF((width() - side) / 2.0, (height() - side) / 2.0, side, side);
}

// 值转换为角度
qreal GaugeWidget::valueToAngle(qreal value) const
{
    qreal ratio = (value - m_minValue) / (m_maxValue - m_minValue);
    return m_startAngle + ratio * m_spanAngle;
}

// 绘制背景
void GaugeWidget::drawBackground(QPainter *painter)
{
    // 绘制圆形背景
    QRectF rect = gaugeRect();
    painter->setPen(Qt::NoPen);

    // 深色背景圆
    QPainterPath path;
    path.addEllipse(rect.adjusted(8, 8, -8, -8));
    painter->setBrush(QColor(30, 30, 46));
    painter->drawPath(path);

    // 外圈边框
    QPen borderPen(QColor(69, 71, 90), 2);
    painter->setPen(borderPen);
    painter->drawEllipse(rect.adjusted(8, 8, -8, -8));
}

// 绘制弧形进度条
void GaugeWidget::drawArcBar(QPainter *painter)
{
    QRectF rect = gaugeRect();
    int arcWidth = qMax(8, static_cast<int>(rect.width() * 0.06));

    // 绘制底部弧（背景弧）
    QPen bgPen(QColor(49, 50, 68), arcWidth);
    bgPen.setCapStyle(Qt::RoundCap);
    painter->setPen(bgPen);
    painter->drawArc(rect.adjusted(20, 20, -20, -20),
                      m_startAngle * 16, m_spanAngle * 16);

    // 绘制前景弧（值弧，带渐变）
    if (m_maxValue > m_minValue) {
        qreal ratio = (m_animatedValue - m_minValue) / (m_maxValue - m_minValue);
        ratio = qBound(0.0, ratio, 1.0);
        int valueSpan = static_cast<int>(ratio * m_spanAngle);

        if (valueSpan != 0) {
            // 创建渐变色
            QColor endColor = m_primaryColor;
            endColor.setAlpha(80);

            QConicalGradient gradient(rect.center(), m_startAngle);
            gradient.setColorAt(0, endColor);
            gradient.setColorAt(ratio, m_primaryColor);

            QPen fgPen(QBrush(gradient), arcWidth);
            fgPen.setCapStyle(Qt::RoundCap);
            painter->setPen(fgPen);
            painter->drawArc(rect.adjusted(20, 20, -20, -20),
                             m_startAngle * 16, valueSpan * 16);
        }
    }
}

// 绘制刻度线
void GaugeWidget::drawTicks(QPainter *painter)
{
    QRectF rect = gaugeRect();
    qreal cx = rect.center().x();
    qreal cy = rect.center().y();
    qreal radius = rect.width() / 2.0 - 30;

    int majorTicks = 10;   // 主刻度数
    int minorTicks = 5;     // 主刻度间小刻度数

    QPen majorPen(QColor(166, 173, 200), 2);
    QPen minorPen(QColor(88, 91, 112), 1);

    // 绘制刻度
    for (int i = 0; i <= majorTicks * minorTicks; i++) {
        qreal ratio = static_cast<qreal>(i) / (majorTicks * minorTicks);
        qreal angle = valueToAngle(m_minValue + ratio * (m_maxValue - m_minValue));
        qreal angleRad = qDegreesToRadians(angle);

        bool isMajor = (i % minorTicks == 0);
        qreal innerR = radius - (isMajor ? 15 : 8);
        qreal outerR = radius;

        qreal x1 = cx + innerR * qCos(angleRad);
        qreal y1 = cy + innerR * qSin(angleRad);
        qreal x2 = cx + outerR * qCos(angleRad);
        qreal y2 = cy + outerR * qSin(angleRad);

        painter->setPen(isMajor ? majorPen : minorPen);
        painter->drawLine(QPointF(x1, y1), QPointF(x2, y2));
    }
}

// 绘制刻度标签
void GaugeWidget::drawLabels(QPainter *painter)
{
    QRectF rect = gaugeRect();
    qreal cx = rect.center().x();
    qreal cy = rect.center().y();
    qreal radius = rect.width() / 2.0 - 50;

    QFont labelFont("Consolas", 8);
    painter->setFont(labelFont);
    painter->setPen(QColor(166, 173, 200));

    int majorTicks = 10;
    for (int i = 0; i <= majorTicks; i++) {
        qreal ratio = static_cast<qreal>(i) / majorTicks;
        qreal value = m_minValue + ratio * (m_maxValue - m_minValue);
        qreal angle = valueToAngle(value);
        qreal angleRad = qDegreesToRadians(angle);

        qreal x = cx + radius * qCos(angleRad);
        qreal y = cy + radius * qSin(angleRad);

        QString text = QString::number(value, 'f', m_decimals > 0 ? 0 : 0);
        if (m_maxValue >= 1000) {
            text = QString::number(static_cast<int>(value));
        }

        QFontMetrics fm(labelFont);
        QRectF textRect(x - fm.boundingRect(text).width() / 2.0,
                        y - fm.height() / 2.0,
                        fm.boundingRect(text).width(),
                        fm.height());
        painter->drawText(textRect, Qt::AlignCenter, text);
    }
}

// 绘制指针
void GaugeWidget::drawNeedle(QPainter *painter)
{
    QRectF rect = gaugeRect();
    qreal cx = rect.center().x();
    qreal cy = rect.center().y();
    qreal radius = rect.width() / 2.0 - 55;

    qreal angle = valueToAngle(m_animatedValue);
    qreal angleRad = qDegreesToRadians(angle);

    qreal endX = cx + radius * qCos(angleRad);
    qreal endY = cy + radius * qSin(angleRad);

    // 指针线
    QPen needlePen(m_primaryColor, 3, Qt::SolidLine, Qt::RoundCap);
    painter->setPen(needlePen);
    painter->drawLine(QPointF(cx, cy), QPointF(endX, endY));

    // 中心圆点
    QRadialGradient dotGradient(cx, cy, 6);
    dotGradient.setColorAt(0, m_primaryColor);
    dotGradient.setColorAt(1, m_primaryColor.darker(150));
    painter->setPen(Qt::NoPen);
    painter->setBrush(dotGradient);
    painter->drawEllipse(QPointF(cx, cy), 6, 6);
}

// 绘制数值文字
void GaugeWidget::drawValueText(QPainter *painter)
{
    QRectF rect = gaugeRect();

    // 数值
    QFont valueFont("Consolas", 24, QFont::Bold);
    painter->setFont(valueFont);
    painter->setPen(m_primaryColor);

    QString valueText = QString::number(m_animatedValue, 'f', m_decimals);
    QRectF valueRect(rect.center().x() - 60,
                     rect.center().y() + 10,
                     120, 35);
    painter->drawText(valueRect, Qt::AlignCenter, valueText);

    // 单位
    QFont unitFont("Consolas", 10);
    painter->setFont(unitFont);
    painter->setPen(QColor(166, 173, 200));

    QRectF unitRect(rect.center().x() - 50,
                    rect.center().y() + 40,
                    100, 20);
    painter->drawText(unitRect, Qt::AlignCenter, m_unit);
}

// 绘制标题文字
void GaugeWidget::drawTitleText(QPainter *painter)
{
    QRectF rect = gaugeRect();

    QFont titleFont("Microsoft YaHei", 12, QFont::Bold);
    painter->setFont(titleFont);
    painter->setPen(QColor(205, 214, 244));

    QRectF titleRect(rect.center().x() - 50,
                     rect.top() + 20,
                     100, 25);
    painter->drawText(titleRect, Qt::AlignCenter, m_title);
}
