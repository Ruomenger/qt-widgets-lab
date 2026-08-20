#include "core/CounterModel.h"

#include <algorithm>
#include <utility>

CounterModel::CounterModel(QObject* parent) : QObject(parent) {}

void CounterModel::setRange(int minimum, int maximum) {
    if (minimum > maximum) {
        std::swap(minimum, maximum);
    }
    if (minimum == m_minimum && maximum == m_maximum) {
        return;
    }
    m_minimum = minimum;
    m_maximum = maximum;
    emit rangeChanged(m_minimum, m_maximum);
    setValue(m_value); // 范围收窄时把当前值收敛进新范围
}

void CounterModel::setValue(int value) {
    const int clamped = clampToRange(value);
    // "值未变化就不发信号"是 Qt 模型类的标准写法:当模型与多个控件(滑块、SpinBox)
    // 互相连接成环时,这个保护是打破 A→B→A 无限信号递归的关键。
    if (clamped == m_value) {
        return;
    }
    m_value = clamped;
    emit valueChanged(m_value);
}

void CounterModel::increment() {
    setValue(m_value + 1);
}

void CounterModel::decrement() {
    setValue(m_value - 1);
}

void CounterModel::reset() {
    setValue(m_minimum);
}

int CounterModel::clampToRange(int value) const {
    return std::clamp(value, m_minimum, m_maximum);
}
