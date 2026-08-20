# Homebrew LLVM 工具链(macOS)
#
# 为什么需要这个文件:
# 1. CMakePresets.json 是纯 JSON,无法执行 `brew --prefix`;而项目要求所有 Homebrew
#    路径动态获取,不得硬编码 /opt/homebrew(Intel 机器上前缀是 /usr/local)。
#    只有工具链文件能在"选定编译器之前"跑 execute_process。
# 2. CMake 4.0 起 CMAKE_OSX_SYSROOT 默认为空,不再自动向编译器传 -isysroot。
#    Apple Clang 内置默认 SDK 路径所以不受影响,但 Homebrew clang 不一定有
#    (当前版本恰好自带指向 CLT SDK 的 cfg 文件,属实现细节,不可依赖);
#    CMake 自身的 framework 查找也需要明确的 SDK 根。这里统一显式解析。
#
# 注意:工具链文件在每次 try_compile 时都会被重新执行,brew/xcrun 都足够快,
# 为保持本文件无状态、易读,不做结果缓存。

if(NOT CMAKE_HOST_APPLE)
    message(FATAL_ERROR "homebrew-llvm-toolchain.cmake 仅适用于 macOS + Homebrew 环境")
endif()

# block() 是 CMake 3.25+ 的作用域块;SCOPE_FOR VARIABLES 让 _qtwl_* 中间变量不泄漏
# 到外层作用域,只把三个结果变量 PROPAGATE 出去。放在工具链里尤其有价值:
# 工具链的变量会进入所有 try_compile 子过程,越干净越好。
block(SCOPE_FOR VARIABLES PROPAGATE QTWL_LLVM_PREFIX QTWL_QT_PREFIX QTWL_MACOS_SDK)
    execute_process(COMMAND brew --prefix llvm
        OUTPUT_VARIABLE QTWL_LLVM_PREFIX
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE _qtwl_rc_llvm)
    execute_process(COMMAND brew --prefix qt
        OUTPUT_VARIABLE QTWL_QT_PREFIX
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE _qtwl_rc_qt)
    if(NOT _qtwl_rc_llvm EQUAL 0 OR NOT _qtwl_rc_qt EQUAL 0)
        message(FATAL_ERROR "brew --prefix llvm/qt 执行失败,请确认已通过 Homebrew 安装 llvm 与 qt")
    endif()

    # SDK 解析优先级:环境变量 SDKROOT(允许用户显式覆盖)> xcrun 查询结果
    if(DEFINED ENV{SDKROOT} AND EXISTS "$ENV{SDKROOT}")
        set(QTWL_MACOS_SDK "$ENV{SDKROOT}")
    else()
        execute_process(COMMAND xcrun --sdk macosx --show-sdk-path
            OUTPUT_VARIABLE QTWL_MACOS_SDK
            OUTPUT_STRIP_TRAILING_WHITESPACE
            RESULT_VARIABLE _qtwl_rc_sdk)
        if(NOT _qtwl_rc_sdk EQUAL 0 OR NOT EXISTS "${QTWL_MACOS_SDK}")
            message(FATAL_ERROR "无法通过 xcrun 定位 macOS SDK;请安装 Xcode 或 Command Line Tools,"
                                "或设置 SDKROOT 环境变量")
        endif()
    endif()
endblock()

set(CMAKE_C_COMPILER "${QTWL_LLVM_PREFIX}/bin/clang")
set(CMAKE_CXX_COMPILER "${QTWL_LLVM_PREFIX}/bin/clang++")

# 显式传 -isysroot(见文件头第 2 点)
set(CMAKE_OSX_SYSROOT "${QTWL_MACOS_SDK}")

# Homebrew Qt 是单架构 bottle:绝不设置 CMAKE_OSX_ARCHITECTURES 去做 universal binary,
# 否则链接另一半架构时会因缺库直接失败。
# 部署目标对齐 Homebrew Qt 的 LC_BUILD_VERSION minos(用 otool -l 实测为 14.0):
# 若低于它,链接期会报 "object file was built for newer macOS version" 警告。
set(CMAKE_OSX_DEPLOYMENT_TARGET "14.0")

# 让 find_package(Qt6) 找到 Homebrew 的 qt keg
list(APPEND CMAKE_PREFIX_PATH "${QTWL_QT_PREFIX}")

# 缓存两个前缀:LLVM 供 Tooling.cmake 定位同套件的 clang-format / clang-tidy,
# Qt 供部署脚本给 macdeployqt 传 -libpath(解析 Homebrew keg 里的框架依赖)
set(QTWL_LLVM_PREFIX "${QTWL_LLVM_PREFIX}" CACHE PATH "Homebrew LLVM 安装前缀" FORCE)
set(QTWL_QT_PREFIX "${QTWL_QT_PREFIX}" CACHE PATH "Homebrew Qt 安装前缀" FORCE)
