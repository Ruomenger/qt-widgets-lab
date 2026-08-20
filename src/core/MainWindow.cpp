#include "core/MainWindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QGridLayout>
#include <QGroupBox>
#include <QKeySequence>
#include <QLCDNumber>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>
#include <QVBoxLayout>

#include "core/CounterModel.h"

namespace {
// 计数器演示用的取值范围
constexpr int kCounterMin = 0;
constexpr int kCounterMax = 100;
} // namespace

// m_counter / m_rangeLabel 都以 this 为父对象挂进所有权树:
// MainWindow 析构时由 Qt 自动回收,无需 delete
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), m_counter(new CounterModel(this)), m_rangeLabel(new QLabel(this)) {
    m_counter->setRange(kCounterMin, kCounterMax);

    setWindowTitle(tr("Qt Widgets Lab"));

    createActions();
    createMenus();
    createToolBar();
    createCentralWidgets();

    // 状态栏:showMessage 显示临时消息;addPermanentWidget 固定显示在右侧
    m_rangeLabel->setText(tr("范围 %1 ~ %2").arg(m_counter->minimum()).arg(m_counter->maximum()));
    statusBar()->addPermanentWidget(m_rangeLabel);
    statusBar()->showMessage(tr("就绪"), 3000);

    // 自定义信号 → 自定义槽,现代函数指针语法:
    // 相比字符串式 SIGNAL()/SLOT() 宏,函数指针写法在编译期检查签名兼容性,
    // 还能直接连接 lambda 与普通函数。
    connect(m_counter, &CounterModel::valueChanged, this, &MainWindow::onCounterChanged);

    // 信号连 lambda 时把 this 作为"上下文对象"(第三个参数):
    // this 析构时连接自动断开,避免 lambda 捕获悬空指针
    connect(m_counter, &CounterModel::rangeChanged, this,
            [this](int minimum, int maximum) { m_rangeLabel->setText(tr("范围 %1 ~ %2").arg(minimum).arg(maximum)); });

    restoreWindowState();
    onCounterChanged(m_counter->value()); // 初始同步一次界面
}

void MainWindow::createActions() {
    // QAction 是"用户意图"的抽象:同一个动作可同时挂到菜单、工具栏与快捷键,
    // 状态(启用/勾选)也只需维护一份。
    m_incrementAction = new QAction(style()->standardIcon(QStyle::SP_ArrowUp), tr("增加(&I)"), this);
    m_incrementAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Plus));
    m_incrementAction->setStatusTip(tr("计数器加一"));
    // 信号连到另一个 QObject 的槽:第三个参数(接收者)决定槽在哪个对象上执行,
    // 连接的生命周期同时绑定收发双方 —— 任一方析构,连接自动断开。
    connect(m_incrementAction, &QAction::triggered, m_counter, &CounterModel::increment);

    m_decrementAction = new QAction(style()->standardIcon(QStyle::SP_ArrowDown), tr("减少(&D)"), this);
    m_decrementAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Minus));
    m_decrementAction->setStatusTip(tr("计数器减一"));
    connect(m_decrementAction, &QAction::triggered, m_counter, &CounterModel::decrement);

    m_resetAction = new QAction(style()->standardIcon(QStyle::SP_BrowserReload), tr("重置(&R)"), this);
    m_resetAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));
    m_resetAction->setStatusTip(tr("计数器归位到下限"));
    connect(m_resetAction, &QAction::triggered, m_counter, &CounterModel::reset);

    m_quitAction = new QAction(tr("退出(&Q)"), this);
    m_quitAction->setShortcut(QKeySequence::Quit); // 平台标准快捷键(macOS 上是 Cmd+Q)
    connect(m_quitAction, &QAction::triggered, this, &QWidget::close);

    m_aboutAction = new QAction(tr("关于(&A)"), this);
    connect(m_aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
}

void MainWindow::createMenus() {
    QMenu* fileMenu = menuBar()->addMenu(tr("文件(&F)"));
    fileMenu->addAction(m_quitAction);

    QMenu* counterMenu = menuBar()->addMenu(tr("计数(&C)"));
    counterMenu->addAction(m_incrementAction);
    counterMenu->addAction(m_decrementAction);
    counterMenu->addSeparator();
    counterMenu->addAction(m_resetAction);

    QMenu* helpMenu = menuBar()->addMenu(tr("帮助(&H)"));
    helpMenu->addAction(m_aboutAction);
}

void MainWindow::createToolBar() {
    QToolBar* toolBar = addToolBar(tr("计数操作"));
    // saveState()/restoreState() 依赖 objectName 识别工具栏,不设会有运行时警告
    toolBar->setObjectName("counterToolBar");
    toolBar->addAction(m_incrementAction);
    toolBar->addAction(m_decrementAction);
    toolBar->addSeparator();
    toolBar->addAction(m_resetAction);
}

void MainWindow::createCentralWidgets() {
    // QMainWindow 的中央区域只挂一个 widget,其余控件都布局在它上面。
    // setCentralWidget 会接管 central 的所有权(重设父对象)。
    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* group = new QGroupBox(tr("计数器"), central);

    m_display = new QLCDNumber(3, group);
    m_display->setSegmentStyle(QLCDNumber::Flat);

    auto* slider = new QSlider(Qt::Horizontal, group);
    slider->setRange(m_counter->minimum(), m_counter->maximum());

    auto* spinBox = new QSpinBox(group);
    spinBox->setRange(m_counter->minimum(), m_counter->maximum());

    // 三方互联:slider / spinBox / model 任何一方变化都会同步另外两方。
    // CounterModel::setValue 里"等值不发信号"的保护打破了 A→B→A 的信号环。
    // (Qt 5 时代 QSpinBox::valueChanged 有重载,需要 qOverload<int>;Qt 6 已唯一。)
    connect(slider, &QSlider::valueChanged, m_counter, &CounterModel::setValue);
    connect(spinBox, &QSpinBox::valueChanged, m_counter, &CounterModel::setValue);
    // 模型信号也可以直接连控件自带的槽,不必经过本窗口中转
    connect(m_counter, &CounterModel::valueChanged, slider, &QSlider::setValue);
    connect(m_counter, &CounterModel::valueChanged, spinBox, &QSpinBox::setValue);

    auto* incrementButton = new QPushButton(tr("+1"), group);
    auto* decrementButton = new QPushButton(tr("-1"), group);
    auto* resetButton = new QPushButton(tr("重置"), group);
    connect(incrementButton, &QPushButton::clicked, m_counter, &CounterModel::increment);
    connect(decrementButton, &QPushButton::clicked, m_counter, &CounterModel::decrement);
    connect(resetButton, &QPushButton::clicked, this, [this] {
        m_counter->reset();
        statusBar()->showMessage(tr("已重置"), 2000);
    });

    // 布局组合:QGridLayout 排标签/显示区,QHBoxLayout 排按钮,QVBoxLayout 纵向组装。
    // 布局对象本身也在父子树里:给布局 addWidget 时,控件会被重设父对象到布局所属 widget。
    auto* grid = new QGridLayout;
    grid->addWidget(new QLabel(tr("当前值"), group), 0, 0);
    grid->addWidget(m_display, 0, 1);
    grid->addWidget(new QLabel(tr("滑块"), group), 1, 0);
    grid->addWidget(slider, 1, 1);
    grid->addWidget(new QLabel(tr("数值框"), group), 2, 0);
    grid->addWidget(spinBox, 2, 1);
    grid->setColumnStretch(1, 1);

    auto* buttonRow = new QHBoxLayout;
    buttonRow->addStretch();
    buttonRow->addWidget(incrementButton);
    buttonRow->addWidget(decrementButton);
    buttonRow->addWidget(resetButton);
    buttonRow->addStretch();

    auto* groupLayout = new QVBoxLayout(group); // 构造时传 widget 等价于 setLayout
    groupLayout->addLayout(grid);
    groupLayout->addLayout(buttonRow);

    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->addWidget(group);
    mainLayout->addStretch();
}

void MainWindow::onCounterChanged(int value) {
    m_display->display(value);
    statusBar()->showMessage(tr("计数:%1").arg(value), 1500);
}

void MainWindow::showAbout() {
    QMessageBox::about(this, tr("关于 Qt Widgets Lab"),
                       tr("<b>Qt Widgets Lab</b><br/>一个用来学习 Qt Widgets 的实验场。<br/>构建于 Qt %1。")
                           .arg(QStringLiteral(QT_VERSION_STR)));
}

void MainWindow::closeEvent(QCloseEvent* event) {
    // QSettings 按 main() 里设置的 Organization/Application 名定位存储
    // (macOS 上是 ~/Library/Preferences 下的 plist 文件)
    QSettings settings;
    settings.setValue("mainWindow/geometry", saveGeometry());
    settings.setValue("mainWindow/state", saveState()); // 工具栏/停靠窗位置
    QMainWindow::closeEvent(event);                     // 交还基类,继续默认关闭流程
}

void MainWindow::restoreWindowState() {
    const QSettings settings;
    if (const auto geometry = settings.value("mainWindow/geometry").toByteArray(); !geometry.isEmpty()) {
        restoreGeometry(geometry);
    } else {
        resize(480, 360); // 首次启动的默认尺寸
    }
    if (const auto state = settings.value("mainWindow/state").toByteArray(); !state.isEmpty()) {
        restoreState(state);
    }
}
