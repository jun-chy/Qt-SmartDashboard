#ifndef WAVE_CHART_WIDGET_H
#define WAVE_CHART_WIDGET_H

#include <QWidget>
#include <QMap>
#include <QColor>

/**
 * @brief 自定义波形图控件 - 实时滚动曲线
 *
 * 使用 QPainter 手绘多通道实时滚动曲线，支持网格线、
 * 图例、自动 Y 轴缩放。适用于传感器数据实时趋势展示。
 *
 * 默认 4 个通道：温度(红)、湿度(蓝)、光照(黄)、气压(绿)
 */
class WaveChartWidget : public QWidget
{
    Q_OBJECT

public:
    // 通道数据结构
    struct ChannelConfig {
        QString name;         // 通道名称
        QColor color;         // 通道颜色
        qreal minRange;        // Y 轴最小值
        qreal maxRange;        // Y 轴最大值
        bool visible;          // 是否可见
    };

    explicit WaveChartWidget(QWidget *parent = nullptr);
    ~WaveChartWidget();

    // 添加数据点到指定通道
    void addData(int channelId, qreal value);

    // 设置通道配置
    void setChannelConfig(int channelId, const ChannelConfig &config);

    // 设置显示的数据点数量（水平方向）
    void setDisplayPoints(int count);

    // 清除所有通道数据
    void clearAllData();

    // 清除指定通道数据
    void clearChannelData(int channelId);

    // 设置通道可见性
    void setChannelVisible(int channelId, bool visible);

    // 获取通道名称列表
    QStringList channelNames() const;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    // 绘制方法
    void drawBackground(QPainter *painter);
    void drawGrid(QPainter *painter);
    void drawAxes(QPainter *painter);
    void drawChannelData(QPainter *painter);
    void drawLegend(QPainter *painter);

    // Y 轴自动缩放
    void autoScaleY(int channelId);

    // 数据存储
    QMap<int, QVector<qreal>> m_channelData;    // 各通道数据队列
    QMap<int, ChannelConfig> m_channelConfigs; // 各通道配置
    int m_displayPoints;                         // 显示点数
    int m_maxChannels;                           // 最大通道数

    // 绘制区域参数
    QRectF m_plotArea;                           // 绘图区域
    static const int kMarginLeft = 65;           // 左边距
    static const int kMarginRight = 20;          // 右边距
    static const int kMarginTop = 20;           // 上边距
    static const int kMarginBottom = 40;        // 下边距
    static const int kDefaultDisplayPoints = 200; // 默认显示点数
};

#endif // WAVE_CHART_WIDGET_H
