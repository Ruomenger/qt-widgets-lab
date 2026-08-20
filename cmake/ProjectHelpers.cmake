# 项目级辅助函数。

# 把源文件登记到全局属性,供 Tooling.cmake 的 format / format-check / tidy target 使用。
# 与构建一样坚持显式列出(不用 file(GLOB)):新文件必须"有意识地"同时进入构建与工具链,
# 避免出现"编译了但没被格式化/检查"的漏网之鱼。
function(qtwl_register_sources)
    set(abs_files "")
    foreach(file IN LISTS ARGN)
        cmake_path(ABSOLUTE_PATH file BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" NORMALIZE)
        list(APPEND abs_files "${file}")
    endforeach()
    set_property(GLOBAL APPEND PROPERTY QTWL_SOURCE_FILES ${abs_files})
endfunction()

# 应用到本项目每个 target 的统一默认设置。
function(qtwl_target_defaults target)
    # target_compile_features 是"按能力声明"的标准指定方式:PUBLIC 让链接者自动继承
    # C++20 要求;配合顶层 CMAKE_CXX_EXTENSIONS=OFF 得到严格的 -std=c++20。
    target_compile_features(${target} PUBLIC cxx_std_20)
    # 警告与 sanitizer 是"使用侧"配置,PRIVATE 即可,不向消费者传播
    target_link_libraries(${target} PRIVATE qtwl::warnings qtwl::sanitizers)
    # 登记 target 名:tidy target 依赖它们,保证静态检查前 AUTOMOC 产物已生成
    set_property(GLOBAL APPEND PROPERTY QTWL_TARGETS ${target})
endfunction()
