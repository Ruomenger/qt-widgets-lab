#pragma once

#include <QMainWindow>

class QAction;
class QLabel;
class QLCDNumber;

class CounterModel;

// 主窗口:演示菜单栏/工具栏/状态栏、手写布局(不用 .ui 文件)、
// 现代函数指针语法的信号槽连接,以及用 QSettings 持久化窗口几何信息。
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    // Qt 事件系统入口之一:重写虚函数即可拦截事件。这里在窗口关闭前保存几何信息。
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onCounterChanged(int value);
    void showAbout();

private:
    void createActions();
    void createMenus();
    void createToolBar();
    void createCentralWidgets();
    void restoreWindowState();

    // 这些指针都不需要手动 delete:它们的父对象是 MainWindow(或其子孙),
    // 父子树析构时由 Qt 自动回收(见 CounterModel.h 里关于所有权树的说明)。
    CounterModel* m_counter = nullptr;
    QLCDNumber* m_display = nullptr;
    QLabel* m_rangeLabel = nullptr;
    QAction* m_incrementAction = nullptr;
    QAction* m_decrementAction = nullptr;
    QAction* m_resetAction = nullptr;
    QAction* m_quitAction = nullptr;
    QAction* m_aboutAction = nullptr;
};
