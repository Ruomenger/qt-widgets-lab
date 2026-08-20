# QTest 惯例:每个测试类一个可执行文件,由 CTest 统一调度。
# 辅助函数消除样板;源文件仍显式传入,不用 GLOB。
function(qtwl_add_test name)
    qt_add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE qtwl_core Qt6::Test)
    qtwl_target_defaults(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 60)
    qtwl_register_sources(${ARGN})
endfunction()

# 纯逻辑单元测试(无事件循环、无应用对象)
qtwl_add_test(tst_counter_model tst_counter_model.cpp)
# 信号槽 + 事件循环测试(QCoreApplication,无 GUI,可跑在无显示环境的 CI 上)
qtwl_add_test(tst_signal_slots tst_signal_slots.cpp)
