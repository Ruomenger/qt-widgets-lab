#include <QApplication>

#include "core/MainWindow.h"

int main(int argc, char* argv[]) {
    // QApplication 必须先于任何 QWidget 创建:它初始化平台集成、字体/样式等全局资源,
    // 并持有 GUI 事件循环。
    QApplication app(argc, argv);

    // 这几项决定 QSettings 的默认存储位置
    // (macOS 上为 ~/Library/Preferences/io.github.ruomenger.qt-widgets-lab.plist)
    QCoreApplication::setOrganizationName(QStringLiteral("Ruomenger"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("ruomenger.github.io"));
    QCoreApplication::setApplicationName(QStringLiteral("qt-widgets-lab"));
    QCoreApplication::setApplicationVersion(QStringLiteral(QTWL_VERSION_STR));

    // 顶层窗口放栈上:main 返回前析构,生命周期恰好被 app 覆盖
    MainWindow window;
    window.show();

    return QApplication::exec(); // 进入事件循环,直到最后一个窗口关闭
}
