# 顶层构建脚本:只做全局性的事情(项目声明、选项、依赖查找、子目录编排),
# 具体 target 的定义放在各自子目录,保持每层职责单一。
#
# <min>...<max> 区间写法的含义:项目用 3.28 的语义即可解析,同时声明"已在 4.4 上验证",
# CMake 会把 3.28~4.4 之间引入的策略(Policy)全部设为 NEW,避免悄悄落回旧行为。
cmake_minimum_required(VERSION 3.28...4.4)

project(qt-widgets-lab
    VERSION 0.1.0
    DESCRIPTION "A playground for learning Qt Widgets with modern CMake"
    HOMEPAGE_URL "https://github.com/Ruomenger/qt-widgets-lab"
    LANGUAGES CXX)

# ---- 全局选项(QTWL = qt-widgets-lab 缩写,本项目所有 CMake 标识符统一用它作前缀) ----
option(QTWL_WERROR "把编译警告当作错误(-Werror)" OFF)
option(QTWL_BUILD_TESTS "构建单元测试" ON)
option(QTWL_BUILD_DOCS "构建 Doxygen 文档" OFF)
option(QTWL_SANITIZE "启用 AddressSanitizer + UndefinedBehaviorSanitizer" OFF)

# ---- CMake 4.4 新特性:cmake_diagnostic() ----
# 为什么用它:CMake 4.4 引入了"构建系统级警告"的分级机制(类似编译器的 -Werror=)。
# install() 里写绝对路径 DESTINATION 会让安装前缀(cmake --install --prefix)失效,
# 是常见低级错误,但该诊断默认是 ignore;这里把它提升为 SEND_ERROR,配置期即拦截。
cmake_diagnostic(SET CMD_INSTALL_ABSOLUTE_DESTINATION SEND_ERROR)

# clangd / clang-tidy 依赖编译数据库(preset 里也设了,这里兜底保证脱离 preset 也可用)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 关闭编译器扩展:配合 target_compile_features(cxx_std_20),得到 -std=c++20 而非 -std=gnu++20。
# 这两个变量只是新 target 的属性初始值,不是全局 flag 注入,不违反"一切基于 target"原则。
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# qt_standard_project_setup() 会开启 AUTOMOC(Q_OBJECT 依赖 moc 生成元对象代码)、
# 设置合理的 Qt CMake 策略与标准安装目录变量。REQUIRES 声明本项目依赖的最低 Qt 策略基线。
find_package(Qt6 6.11 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup(REQUIRES 6.8)

include(ProjectHelpers)   # qtwl_target_defaults() / qtwl_register_sources()
include(CompilerWarnings) # qtwl::warnings / qtwl::sanitizers 两个 INTERFACE target

add_subdirectory(src)

if(QTWL_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 6.11 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()

if(QTWL_BUILD_DOCS)
    add_subdirectory(docs)
endif()

# format / format-check / tidy 便捷 target;必须在所有 qtwl_register_sources() 之后 include
include(Tooling)

# 在源码根目录放一个指向当前构建目录 compile_commands.json 的符号链接,
# clangd 打开仓库即可用。CREATE_LINK 允许目标暂不存在(悬空链接),配置结束后文件即生成。
# 注意:多个构建目录(default / asan)时,最后一次配置的 preset 胜出。
file(CREATE_LINK "${CMAKE_BINARY_DIR}/compile_commands.json"
     "${CMAKE_SOURCE_DIR}/compile_commands.json" SYMBOLIC)
