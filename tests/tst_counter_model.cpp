// 纯逻辑单元测试:不涉及事件循环,也不需要应用对象。
// QTEST_APPLESS_MAIN 生成的 main() 不创建 QApplication/QCoreApplication,最轻量;
// 只要被测代码不触碰事件循环、定时器、GUI 资源,就可以用它。
#include <QTest>

#include "core/CounterModel.h"

class TestCounterModel : public QObject {
    Q_OBJECT

private slots: // QTest 约定:private slots 里的每个函数都是一个测试用例
    void defaultsAreSane();
    void clampsToRange_data(); // 数据驱动测试:同名 + _data 后缀的函数负责造表格数据
    void clampsToRange();
    void swapsInvertedRange();
    void narrowingRangeClampsCurrentValue();
    void resetGoesToMinimum();
};

void TestCounterModel::defaultsAreSane() {
    CounterModel counter;
    QCOMPARE(counter.value(), 0);
    QVERIFY(counter.minimum() <= counter.maximum());
}

void TestCounterModel::clampsToRange_data() {
    QTest::addColumn<int>("input");
    QTest::addColumn<int>("expected");
    // 每个 newRow 会作为独立子用例运行与报告
    QTest::newRow("range-inside") << 42 << 42;
    QTest::newRow("below-minimum") << -5 << 0;
    QTest::newRow("above-maximum") << 1000 << 100;
}

void TestCounterModel::clampsToRange() {
    QFETCH(int, input); // 从当前数据行取出对应列
    QFETCH(int, expected);

    CounterModel counter;
    counter.setRange(0, 100);
    counter.setValue(input);
    QCOMPARE(counter.value(), expected);
}

void TestCounterModel::swapsInvertedRange() {
    CounterModel counter;
    counter.setRange(50, 10); // min > max,应自动交换
    QCOMPARE(counter.minimum(), 10);
    QCOMPARE(counter.maximum(), 50);
}

void TestCounterModel::narrowingRangeClampsCurrentValue() {
    CounterModel counter;
    counter.setRange(0, 100);
    counter.setValue(80);
    counter.setRange(0, 50); // 范围收窄,当前值应收敛到新上限
    QCOMPARE(counter.value(), 50);
}

void TestCounterModel::resetGoesToMinimum() {
    CounterModel counter;
    counter.setRange(5, 20);
    counter.setValue(15);
    counter.reset();
    QCOMPARE(counter.value(), 5);
}

QTEST_APPLESS_MAIN(TestCounterModel)
// 测试类定义在 .cpp 里(而非头文件),需要手动包含 moc 产物;
// AUTOMOC 看到这行 include 就会为本文件生成对应的 .moc
#include "tst_counter_model.moc"
