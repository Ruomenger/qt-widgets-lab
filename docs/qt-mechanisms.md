# Qt 核心机制学习笔记

配合 `src/core` 里的示例代码阅读,代码中的注释标注了每个机制的落点。

## Q_OBJECT 与 moc

C++ 没有原生反射,Qt 用**代码生成**补齐:moc(Meta-Object Compiler)扫描带
`Q_OBJECT` 宏的类,生成一份"元对象"代码(`staticMetaObject`、信号的发射实现、
`qt_static_metacall` 分发函数等)。CMake 的 `AUTOMOC`(由
`qt_standard_project_setup()` 开启)会自动完成这一步:

- 类定义在**头文件**里:moc 产物被汇总编译进 `mocs_compilation.cpp`;
- 类定义在 **.cpp** 里(常见于测试):需要在文件末尾手动
  `#include "本文件名.moc"`,给 AUTOMOC 一个生成信号。

**忘写 `Q_OBJECT` 的典型症状**:链接期报
`undefined symbols: vtable for X / X::staticMetaObject`,或
`connect` 函数指针写法直接编译失败。

## 父子对象与内存管理

`QObject` 构成一棵所有权树:父对象析构时自动 `delete` 所有子对象。所以 Qt 代码
可以大量使用裸 `new` 而不泄漏 —— 关键是**每个对象都要有归宿**:

- 构造时传 parent:`new CounterModel(this)`;
- 挂进布局:`layout->addWidget(w)` 会把 `w` 重设父对象为布局所属 widget;
- `setCentralWidget(w)` / `addToolBar(...)` 等接口同样接管所有权。

栈上对象(如 `main()` 里的 `MainWindow window`)不挂父对象,靠作用域析构。
**不要**对挂了父对象的指针再手动 `delete`(会双重释放),也不要用
`std::unique_ptr` 与父子树抢所有权。

## 信号与槽

- **现代函数指针语法**(推荐):
  `connect(sender, &Sender::signal, receiver, &Receiver::slot);`
  编译期检查签名兼容性,支持连接 lambda 与普通函数;
  旧字符串式 `SIGNAL()/SLOT()` 只能运行期报错。
- **连接类型**:
  | 类型 | 行为 |
  |---|---|
  | `AutoConnection`(默认) | 同线程按 Direct、跨线程按 Queued |
  | `DirectConnection` | emit 处同步调用槽,相当于函数调用 |
  | `QueuedConnection` | 调用打包成事件投递到接收者线程的事件队列,依赖事件循环 |
  | `UniqueConnection` | 修饰位,防止同一对信号槽重复连接 |
- **生命周期**:连接绑定收发双方,任一方析构自动断开。连接 lambda 时把上下文
  对象作为第三个参数传入(`connect(obj, &X::sig, this, [this]{...})`),
  让连接跟随 `this` 析构,避免悬空捕获。
- **信号环**:模型与多个控件互联(slider ↔ model ↔ spinbox)会成环,靠 setter 里
  "等值不发信号"的保护打破递归 —— 见 `CounterModel::setValue`。

## 事件与事件循环

`QApplication::exec()` 进入事件循环,分发窗口系统事件、定时器与 queued 信号调用。
两种参与方式:

- **重写事件处理虚函数**:如 `MainWindow::closeEvent()` 在关闭前保存窗口状态;
- **事件循环驱动的机制**:queued connection、`QTimer` 等,没有运转中的事件循环
  就不会被投递 —— 见 `tst_signal_slots.cpp` 里对 `processEvents()` 的演示。

## QSettings

按 `QCoreApplication` 上设置的 organization/application 名定位存储(macOS 是
`~/Library/Preferences/<bundle-id>.plist`,Linux 是 INI 文件,Windows 是注册表)。
示例中 `saveGeometry()/restoreGeometry()` 持久化窗口几何,
`saveState()/restoreState()` 持久化工具栏/停靠窗布局(依赖控件的 `objectName`)。
