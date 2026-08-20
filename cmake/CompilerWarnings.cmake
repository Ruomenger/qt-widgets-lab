# 警告与 sanitizer 都做成 INTERFACE target:不污染全局 CMAKE_CXX_FLAGS,
# 谁需要谁链接,选项跟着 target 走 —— 现代 CMake 的"一切基于 target"原则。

add_library(qtwl_warnings INTERFACE)
add_library(qtwl::warnings ALIAS qtwl_warnings)
target_compile_options(qtwl_warnings INTERFACE -Wall -Wextra -Wpedantic)
if(QTWL_WERROR)
    target_compile_options(qtwl_warnings INTERFACE -Werror)
endif()

add_library(qtwl_sanitizers INTERFACE)
add_library(qtwl::sanitizers ALIAS qtwl_sanitizers)
if(QTWL_SANITIZE)
    # 编译与链接都要传 -fsanitize:链接期由 clang 驱动链入 ASan/UBSan 运行时库,
    # 并自动为可执行文件添加指向 LLVM 运行时目录的 rpath。
    # -fno-sanitize-recover=all 让 UBSan 命中即失败(否则只打印继续跑,测试会漏报)。
    set(_qtwl_sanitize_flags -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_compile_options(qtwl_sanitizers INTERFACE ${_qtwl_sanitize_flags} -fno-sanitize-recover=all)
    target_link_options(qtwl_sanitizers INTERFACE ${_qtwl_sanitize_flags})
    unset(_qtwl_sanitize_flags)
endif()
