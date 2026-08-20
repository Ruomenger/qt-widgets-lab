# qt-widgets-lab

一个用于**学习 Qt Widgets** 的 C++20 实验场:按主流开源项目规范组织,
现代 CMake(target 化、presets、`FILE_SET HEADERS`)、QTest 单元测试、
clang-format / clang-tidy / GitHub Actions 开箱可用。界面全部手写布局代码,不用 `.ui` 文件。

## 环境要求

| 依赖 | 版本 | 说明 |
|---|---|---|
| macOS | Apple Silicon | 工具链文件仅支持 macOS + Homebrew |
| CMake | ≥ 3.31(开发验证于 4.4) | presets schema 10 需要 3.31+ |
| Qt | 6.11+(Homebrew) | `brew install qt` |
| LLVM | Homebrew clang(非 Apple Clang) | `brew install llvm`,同时提供 clang-format / clang-tidy |
| Ninja | 任意近期版本 | `brew install ninja` |

所有 Homebrew 路径都在 `cmake/homebrew-llvm-toolchain.cmake` 里通过 `brew --prefix`
**动态解析**,不硬编码 `/opt/homebrew`,Intel 机器(前缀 `/usr/local`)同样可用。

## 快速开始

```bash
# 配置(Ninja Multi-Config,一次覆盖 Debug/Release/RelWithDebInfo)
cmake --preset default

# 构建 + 测试(Debug)
cmake --build --preset debug
ctest --preset debug

# 或者一条命令跑完 configure + build + test
cmake --workflow --preset debug

# 运行
open build/default/src/Debug/qt-widgets-lab.app
```

其他常用 preset:

```bash
cmake --build --preset release          # Release 构建
cmake --workflow --preset asan          # ASan + UBSan 全流程(独立构建目录 build/asan)
cmake --build --preset format-check     # clang-format 检查(CI 同款)
cmake --build --preset tidy             # clang-tidy 静态检查
cmake --build --preset debug --target format   # 就地格式化全部源文件
```

> presets schema 用的是 **10**(CMake 3.31+)。CMake 4.4 最高支持 12,但 12 会把
> 能解析该文件的最低 CMake 版本抬到 4.4,与 `cmake_minimum_required(3.28...4.4)`
> 的下限矛盾,且新增字段本项目用不到。

## 目录结构

```
├── CMakeLists.txt            # 顶层:项目声明、选项、依赖、子目录编排
├── CMakePresets.json         # configure/build/test/workflow presets(schema 10)
├── cmake/
│   ├── homebrew-llvm-toolchain.cmake  # 编译器/SDK/Qt 路径动态解析(见下文"两个坑")
│   ├── CompilerWarnings.cmake         # qtwl::warnings / qtwl::sanitizers INTERFACE target
│   ├── ProjectHelpers.cmake           # 项目辅助函数
│   └── Tooling.cmake                  # format / format-check / tidy target
├── src/
│   ├── core/                 # 静态库 qtwl_core:应用与测试共同链接
│   └── app/                  # main.cpp(qt-widgets-lab.app)
├── tests/                    # QTest + CTest
├── docs/                     # 学习笔记 + Doxygen 配置(QTWL_BUILD_DOCS=ON)
└── .github/workflows/        # CI:configure + build + test + format-check + tidy
```

**头文件为什么放 `src/` 内而不用顶层 `include/`**:核心静态库是项目内部产物,
不作为 SDK 对外安装,头源同目录最方便浏览与修改;公共头通过 CMake 4.x 的
`FILE_SET HEADERS` 管理(include 路径随 target 自动传播),将来若要拆成对外库,
`install(TARGETS ... FILE_SET HEADERS)` 即可平滑迁移。

## 构建选项

| 选项 | 默认 | 说明 |
|---|---|---|
| `QTWL_WERROR` | OFF | 警告当错误(`-Werror`) |
| `QTWL_BUILD_TESTS` | ON | 构建单元测试 |
| `QTWL_BUILD_DOCS` | OFF | Doxygen 文档(需 `brew install doxygen`) |
| `QTWL_SANITIZE` | OFF | ASan + UBSan(`asan` preset 已自动开启) |

## macOS + Homebrew LLVM 的两个已知坑(本项目已处理)

**1. CMake 4.0 起不再自动传 `-isysroot`。**
`CMAKE_OSX_SYSROOT` 默认为空,CMake 不再替编译器指定 macOS SDK。Apple Clang 内置
默认 SDK 路径所以无感,但 Homebrew clang 不保证有(当前版本恰好自带指向
CommandLineTools SDK 的配置文件,属实现细节,不可依赖);CMake 自身的 framework
查找也需要明确的 SDK 根。因此工具链文件里显式执行
`xcrun --sdk macosx --show-sdk-path` 解析 SDK 并设置 `CMAKE_OSX_SYSROOT`
(也可用环境变量 `SDKROOT` 覆盖)。

**2. Homebrew 的 Qt 是单架构 bottle。**
不要设置 `CMAKE_OSX_ARCHITECTURES` 做 universal binary,否则链接另一半架构时会
因缺库直接失败。同时 `CMAKE_OSX_DEPLOYMENT_TARGET` 不能低于 Homebrew Qt 的构建
目标(用 `otool -l` 查其 `LC_BUILD_VERSION minos`,当前为 14.0),否则链接期报
"object file was built for newer macOS version" 警告 —— 工具链文件已设为 `14.0`。

## 测试

QTest + CTest。选 QTest 而非 Catch2/GoogleTest 的理由:`QSignalSpy`、事件模拟、
数据驱动测试(`_data` 函数 + `QFETCH`)都是原生能力,与"学习 Qt"的目标一致,
且无需引第三方依赖。

- `tests/tst_counter_model.cpp` —— 纯逻辑测试(`QTEST_APPLESS_MAIN`,无应用对象)
- `tests/tst_signal_slots.cpp` —— 信号槽 + 事件循环测试(`QTEST_GUILESS_MAIN`,
  含 `QSignalSpy`、direct/queued connection 行为对比),无 GUI 依赖,可在无显示环境的 CI 运行

## 代码质量工具

- `.clang-format`:Go 风格取向(大括号同行、`int* p`、120 列、4 空格缩进、
  include 按 Qt / 标准库 / 第三方 / 本项目分组排序)
- `.clang-tidy`:bugprone / modernize / performance / readability / cppcoreguidelines
  的务实子集,排除项与理由见文件头注释(主要是 Qt 父子内存模型与 moc/宏展开的误报)
- 根目录的 `compile_commands.json` 是配置期自动创建的符号链接,指向当前构建目录,
  clangd 打开仓库即用
- 三个便捷 target:`format`(就地格式化)、`format-check`(CI 用)、`tidy`

## 部署自包含 .app

```bash
cmake --build --preset release
cmake --install build/default --config Release --prefix dist
```

安装脚本(`qt_generate_deploy_app_script`)会调用 macdeployqt 把 Qt 框架与插件
拷入 bundle,`dist/qt-widgets-lab.app` 可直接分发到未安装 Qt 的机器。

> **已知噪音**:macdeployqt 处理 Homebrew Qt 时会对若干**可选插件**
> (virtualkeyboard、qsvg、qpdf 等)打印 `ERROR: Cannot resolve rpath` ——
> 这些插件内嵌的 rpath 指向 Homebrew 构建期路径,macdeployqt 无法解析。
> 结果只是这几个本项目用不到的插件不可用;主程序及其全部依赖框架
> (QtCore/QtGui/QtWidgets 等)均正确入包,产物可正常运行。deploy 选项里的
> `-libpath`(见 `src/CMakeLists.txt`)已把可解析的依赖补齐;若需要完全干净的
> 分发链路,建议改用 Qt 官方安装器的 Qt 套件。

## 学习笔记

Qt 核心机制(Q_OBJECT 与 moc、父子对象内存管理、信号槽连接类型、事件循环、
QSettings)的整理见 [docs/qt-mechanisms.md](docs/qt-mechanisms.md),
示例代码中的注释标注了每个机制的落点。

## License

[MIT](LICENSE)
