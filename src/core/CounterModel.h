#pragma once

#include <QObject>

// 一个最小的"业务模型":带范围约束的计数器。
//
// Qt 机制 —— Q_OBJECT 与 moc:
// 凡是要声明信号/槽、参与元对象系统(运行期反射、属性系统、跨线程的 queued
// connection 投递)的类,必须 1) 继承 QObject,2) 在类体第一行写 Q_OBJECT 宏。
// 构建时 moc(Meta-Object Compiler)扫描该宏,为类生成 staticMetaObject、信号
// 发射函数等实现(本项目由 CMake 的 AUTOMOC 自动完成,产物在 build 目录)。
// 忘写 Q_OBJECT 的典型症状:链接报 "undefined symbols: vtable / staticMetaObject"。
class CounterModel : public QObject {
    Q_OBJECT

public:
    // Qt 机制 —— 父子对象内存管理:QObject 构成一棵所有权树,父对象析构时自动
    // delete 全部子对象。因此 Qt 代码大量使用裸 new 而不泄漏 —— 前提是挂对父对象。
    explicit CounterModel(QObject* parent = nullptr);

    [[nodiscard]] int value() const { return m_value; }
    [[nodiscard]] int minimum() const { return m_minimum; }
    [[nodiscard]] int maximum() const { return m_maximum; }

    // 设定取值范围;若 minimum > maximum 自动交换;当前值越界时收敛到边界。
    void setRange(int minimum, int maximum);

public slots:
    // 槽本质是普通成员函数(直接调用完全合法);放进 slots 段是让 moc 把它们登记进
    // 元对象系统,以支持字符串式连接、QMetaObject::invokeMethod 等运行期用法。
    void setValue(int value);
    void increment();
    void decrement();
    void reset();

signals:
    // 信号只写声明,实现由 moc 生成;emit 是空宏,仅作可读性标注。
    void valueChanged(int value);
    void rangeChanged(int minimum, int maximum);

private:
    [[nodiscard]] int clampToRange(int value) const;

    int m_value = 0;
    int m_minimum = 0;
    int m_maximum = 99;
};
