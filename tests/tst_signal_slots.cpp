// 信号槽与事件循环测试。
// QTEST_GUILESS_MAIN 创建 QCoreApplication(无 GUI):queued connection 的投递
// 依赖事件循环,所以需要应用对象;但不需要窗口系统,因此可以在无显示环境(CI)运行。
#include <QCoreApplication>
#include <QSignalSpy>
#include <QTest>

#include "core/CounterModel.h"

class TestSignalSlots : public QObject {
    Q_OBJECT

private slots:
    void emitsValueChangedOnce();
    void noSignalWhenValueUnchanged();
    void lambdaSlotReceivesValue();
    void queuedConnectionNeedsEventLoop();
};

void TestSignalSlots::emitsValueChangedOnce() {
    CounterModel counter;
    // QSignalSpy 本质是一个连接到目标信号的槽,把每次发射的参数记录成列表
    QSignalSpy spy(&counter, &CounterModel::valueChanged);
    QVERIFY(spy.isValid());

    counter.increment();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.takeFirst().at(0).toInt(), 1);
}

void TestSignalSlots::noSignalWhenValueUnchanged() {
    CounterModel counter;
    counter.setValue(7);

    QSignalSpy spy(&counter, &CounterModel::valueChanged);
    counter.setValue(7); // 等值写入不应发信号(这是打破 UI 双向绑定信号环的保护)

    QCOMPARE(spy.count(), 0);
}

void TestSignalSlots::lambdaSlotReceivesValue() {
    CounterModel counter;
    int observed = -1;
    // 现代函数指针语法同样适用于 lambda。默认 Qt::DirectConnection(同线程)下,
    // emit 相当于同步函数调用:setValue 返回时 lambda 已执行完毕。
    connect(&counter, &CounterModel::valueChanged, &counter, [&observed](int value) { observed = value; });

    counter.setValue(42);

    QCOMPARE(observed, 42);
}

void TestSignalSlots::queuedConnectionNeedsEventLoop() {
    CounterModel counter;
    int observed = -1;
    // Qt::QueuedConnection:信号发射时不直接调用槽,而是把调用打包成事件,
    // 投递到接收者所属线程的事件队列 —— 这正是 Qt 跨线程通信安全的机制。
    connect(
        &counter, &CounterModel::valueChanged, &counter, [&observed](int value) { observed = value; },
        Qt::QueuedConnection);

    counter.setValue(9);
    QCOMPARE(observed, -1); // 事件循环尚未运转,槽还没被调用

    QCoreApplication::processEvents(); // 手动泵一次事件循环,排队的调用此刻执行
    QCOMPARE(observed, 9);
}

QTEST_GUILESS_MAIN(TestSignalSlots)
#include "tst_signal_slots.moc"
