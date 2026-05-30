#ifndef STATUS_PANEL_H
#define STATUS_PANEL_H

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>

/**
 * @brief 状态面板控件 - 传感器值显示面板
 *
 * 以卡片形式显示传感器当前值，包含设备连接状态指示灯、
 * 温度/湿度/光照/气压数值显示。支持颜色变化指示异常状态。
 */
class StatusPanel : public QWidget
{
    Q_OBJECT

public:
    explicit StatusPanel(QWidget *parent = nullptr);
    ~StatusPanel();

    // 更新传感器值
    void updateSensorValue(const QString &sensor, qreal value);

    // 更新连接状态
    void setConnectionStatus(bool connected);

    // 更新数据记录状态
    void setLoggingStatus(bool logging);

    // 重置所有显示值
    void resetValues();

private:
    // 创建卡片组件
    QFrame *createCard(const QString &title, const QString &unit,
                        const QColor &indicatorColor);
    void updateCardValue(int index, qreal value);
    void updateCardColor(int index, const QColor &color);

    // 卡片组件存储
    struct CardInfo {
        QFrame *frame;
        QLabel *titleLabel;
        QLabel *valueLabel;
        QLabel *unitLabel;
        QLabel *statusIndicator;   // 状态指示灯
        QString sensorName;
        qreal currentValue;
    };

    QVector<CardInfo> m_cards;    // 卡片列表

    // 顶部状态栏组件
    QLabel *m_connectionStatusLabel;
    QLabel *m_connectionIndicator;
    QLabel *m_loggingStatusLabel;
    QLabel *m_loggingIndicator;

    // 主布局
    QVBoxLayout *m_mainLayout;
    QHBoxLayout *m_statusBarLayout;
    QGridLayout *m_cardsLayout;
};

#endif // STATUS_PANEL_H
