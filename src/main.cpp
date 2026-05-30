/**
 * @file main.cpp
 * @brief Qt-SmartDashboard 程序入口
 *
 * 初始化 Qt 应用程序，加载全局样式表，创建并显示主窗口。
 */

#include <QApplication>
#include <QFile>
#include <QDebug>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    // 创建 Qt 应用程序
    QApplication app(argc, argv);

    // 设置应用程序信息
    QApplication::setApplicationName("Qt-SmartDashboard");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("SmartDashboard");

    // 加载全局样式表
    QFile styleFile(":/style.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString styleSheet = QString::fromUtf8(styleFile.readAll());
        app.setStyleSheet(styleSheet);
        styleFile.close();
        qDebug() << "样式表加载成功";
    } else {
        // 尝试从外部文件加载（开发调试用）
        QFile externalStyle("style.qss");
        if (externalStyle.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString styleSheet = QString::fromUtf8(externalStyle.readAll());
            app.setStyleSheet(styleSheet);
            externalStyle.close();
            qDebug() << "从外部文件加载样式表";
        } else {
            qWarning() << "样式表加载失败，使用默认主题";
        }
    }

    // 创建并显示主窗口
    MainWindow mainWindow;
    mainWindow.setWindowTitle("Qt-SmartDashboard - 智能仪表盘监控系统 v1.0.0");
    mainWindow.resize(1280, 800);
    mainWindow.show();

    // 进入事件循环
    return app.exec();
}
