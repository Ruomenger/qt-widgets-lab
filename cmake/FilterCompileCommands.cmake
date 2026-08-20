# 脚本模式(cmake -P)运行:把 Ninja Multi-Config 生成的 compile_commands.json
# 过滤成只含指定配置的条目。
#
# 背景:Multi-Config 的编译数据库对每个源文件含 Debug/Release/RelWithDebInfo 三条
# 记录,clang-tidy 只取第一条 —— 若命中的是未构建过的配置,其 AUTOMOC 产物目录
# (*.moc 所在的 include_<CONFIG>)不存在,会报 "file not found" 硬错误。
#
# 用法:cmake -DINPUT=<in.json> -DOUTPUT=<out.json> -DCONFIG=<Debug|...> -P 本文件

foreach(var INPUT OUTPUT CONFIG)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "缺少参数 -D${var}=...")
    endif()
endforeach()

file(READ "${INPUT}" _db)
string(JSON _count LENGTH "${_db}")

set(_entries "")
if(_count GREATER 0)
    math(EXPR _last "${_count} - 1")
    foreach(i RANGE ${_last})
        string(JSON _entry GET "${_db}" ${i})
        # Multi-Config 的对象文件路径形如 .../CMakeFiles/<tgt>.dir/<CONFIG>/foo.cpp.o
        string(JSON _obj GET "${_entry}" output)
        if(_obj MATCHES "/${CONFIG}/")
            list(APPEND _entries "${_entry}")
        endif()
    endforeach()
endif()

list(JOIN _entries ",\n" _joined)
file(WRITE "${OUTPUT}" "[\n${_joined}\n]\n")
