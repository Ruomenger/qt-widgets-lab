# ---- 核心静态库:qtwl_core ----
# 业务/界面逻辑都放这里,应用与测试同时链接它:
# 测试不必重复编译业务代码,也不会和应用的 main() 冲突。
qt_add_library(qtwl_core STATIC)

# CMake 4.x 时代的公共头文件管理:FILE_SET HEADERS。
# 为什么用它:相比手写 target_include_directories,FILE_SET 把"头文件属于哪个 target、
# 以哪个目录为根对外可见"变成 target 自身的属性 —— BASE_DIRS 会自动进入
# (INTERFACE_)INCLUDE_DIRECTORIES,将来 install()/export 也能整体搬运头文件。
target_sources(qtwl_core
    PRIVATE
        core/CounterModel.cpp
        core/MainWindow.cpp
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES
            core/CounterModel.h
            core/MainWindow.h)

# PUBLIC:公共头里出现了 QObject/QMainWindow 类型,链接者也需要 Qt 的头与库
target_link_libraries(qtwl_core PUBLIC Qt6::Widgets)
qtwl_target_defaults(qtwl_core)

qtwl_register_sources(
    core/CounterModel.h
    core/CounterModel.cpp
    core/MainWindow.h
    core/MainWindow.cpp
    app/main.cpp)

# ---- 应用可执行程序 ----
qt_add_executable(qt-widgets-lab app/main.cpp)
target_link_libraries(qt-widgets-lab PRIVATE qtwl_core)
target_compile_definitions(qt-widgets-lab PRIVATE QTWL_VERSION_STR="${PROJECT_VERSION}")
qtwl_target_defaults(qt-widgets-lab)

# macOS 上打成 .app bundle
set_target_properties(qt-widgets-lab PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.ruomenger.qt-widgets-lab"
    MACOSX_BUNDLE_BUNDLE_NAME "Qt Widgets Lab"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")

# ---- 安装与部署 ----
# DESTINATION 用相对路径(顶层已把 CMD_INSTALL_ABSOLUTE_DESTINATION 提升为错误)
install(TARGETS qt-widgets-lab BUNDLE DESTINATION .)

# qt_generate_deploy_app_script 生成的脚本在 `cmake --install` 时调用 macdeployqt,
# 把 Qt 框架与插件拷入 .app 并改写链接路径,得到自包含、可分发的应用。
# -libpath 指向 Homebrew Qt 的 lib 目录:否则 macdeployqt 解析不了 Homebrew keg 里
# 部分插件(如 virtualkeyboard)对其框架的 @rpath 依赖,会刷 ERROR。
qt_generate_deploy_app_script(
    TARGET qt-widgets-lab
    OUTPUT_SCRIPT qtwl_deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
    DEPLOY_TOOL_OPTIONS "-libpath=${QTWL_QT_PREFIX}/lib")
install(SCRIPT ${qtwl_deploy_script})
