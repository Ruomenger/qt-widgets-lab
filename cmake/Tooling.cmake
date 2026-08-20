# 便捷 target:format(就地格式化)/ format-check(只检查,CI 用)/ tidy(静态检查)。
# 工具一律取自 Homebrew LLVM(与编译器同套件),保证本地与 CI 行为一致。

get_property(_qtwl_sources GLOBAL PROPERTY QTWL_SOURCE_FILES)
if(NOT _qtwl_sources)
    message(FATAL_ERROR "Tooling.cmake 必须在所有 qtwl_register_sources() 调用之后 include")
endif()

find_program(QTWL_CLANG_FORMAT clang-format HINTS "${QTWL_LLVM_PREFIX}/bin" REQUIRED)
find_program(QTWL_CLANG_TIDY clang-tidy HINTS "${QTWL_LLVM_PREFIX}/bin" REQUIRED)

add_custom_target(format
    COMMAND "${QTWL_CLANG_FORMAT}" -i --style=file ${_qtwl_sources}
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "clang-format:就地格式化全部源文件"
    VERBATIM)

add_custom_target(format-check
    COMMAND "${QTWL_CLANG_FORMAT}" --dry-run --Werror --style=file ${_qtwl_sources}
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "clang-format:检查格式(--dry-run --Werror,不修改文件)"
    VERBATIM)

# clang-tidy 只需分析 .cpp(编译数据库里只有翻译单元);
# 头文件由 .clang-tidy 的 HeaderFilterRegex 随其包含者一并检查。
set(_qtwl_tidy_sources ${_qtwl_sources})
list(FILTER _qtwl_tidy_sources INCLUDE REGEX "\\.cpp$")

# Ninja Multi-Config 的编译数据库对每个源文件含全部配置的条目,clang-tidy 只取第一条,
# 可能命中未构建的配置(其 AUTOMOC 产物不存在)。先过滤出当前配置($<CONFIG>)的条目。
add_custom_target(tidy
    COMMAND "${CMAKE_COMMAND}"
            -DINPUT=${CMAKE_BINARY_DIR}/compile_commands.json
            -DOUTPUT=${CMAKE_BINARY_DIR}/tidy-$<CONFIG>/compile_commands.json
            -DCONFIG=$<CONFIG>
            -P "${PROJECT_SOURCE_DIR}/cmake/FilterCompileCommands.cmake"
    COMMAND "${QTWL_CLANG_TIDY}" -p "${CMAKE_BINARY_DIR}/tidy-$<CONFIG>" --quiet ${_qtwl_tidy_sources}
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "clang-tidy:静态检查(当前配置:$<CONFIG>)"
    VERBATIM)

# tidy 先构建项目 target:测试里 #include "*.moc" 的产物由 AUTOMOC 在构建期生成
get_property(_qtwl_targets GLOBAL PROPERTY QTWL_TARGETS)
add_dependencies(tidy ${_qtwl_targets})

unset(_qtwl_sources)
unset(_qtwl_tidy_sources)
unset(_qtwl_targets)
