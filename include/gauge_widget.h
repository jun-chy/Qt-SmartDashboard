#ifndef GAUGE_WIDGET_H
#define GAUGE_WIDGET_H

#include <QWidget>
#include <QPropertyAnimation>
#include <QColor>

/**
 * @brief 自定义仪表盘控件 - 弧形仪表盘
 *
 * 使用 QPainter 手绘弧形进度条、渐变色、刻度线、数值显示，
 * 支持动画过渡效果。适用于温度、湿度、光照、气压等传感器数值展示。
 */
class GaugeWidget : public QWidget
{
    Q_OBJECT

    // 动画使用的属性
    Q_PROPERTY(qreal animatedValue READ animatedValue WRITE setAnimatedValue NOTIFY animatedValueChanged)

public:
    explicit GaugeWidget(QWidget *parent = nullptr);
    ~GaugeWidget();

    // 设置仪表盘标题
    void setTitle(const QString &title);

    // 设置单位
    void setUnit(const QString &unit);

    // 设置值域范围
    void setRange(qreal min, qreal max);

    // 设置当前值（触发动画过渡）
    void setValue(qreal value);

    // 设置弧形起止角度
    void setAngleRange(int startAngle, int spanAngle);

    // 设置主颜色（渐变起始色）
    void setPrimaryColor(const QColor &color);

    // 获取当前值
    qreal value() const;

    // 获取动画中的值
    qreal animatedValue() const;

    // 设置小数位数
    void setDecimals(int decimals);

signals:
    void animatedValueChanged();
    void valueChanged(qreal value);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    // 绘制方法
    void drawBackground(QPainter *painter);
    void drawArcBar(QPainter *painter);
    void drawTicks(QPainter *painter);
    void drawLabels(QPainter *painter);
    void drawNeedle(QPainter *painter);
    void drawValueText(QPainter *painter);
    void drawTitleText(QPainter *painter);

    // 坐标转换
    QRectF gaugeRect() const;
    qreal valueToAngle(qreal value) const;

    // 属性
    QString m_title;               // 标题
    QString m_unit;                // 单位
    qreal m_minValue;              // 最小值
    qreal m_maxValue;              // 最大值
    qreal m_value;                 // 当前值
    qreal m_animatedValue;        // 动画值
    int m_startAngle;              // 起始角度（默认 225°）
    int m_spanAngle;               // 跨越角度（默认 -270°）
    QColor m_primaryColor;         // 主颜色
    int m_decimals;                // 小数位数

    // 动画
    QPropertyAnimation *m_animation;   // 动画对象
    static const int kAnimationDuration = 300;  // 动画时长 ms
};

#endif // GAUGE_WIDGET_H
