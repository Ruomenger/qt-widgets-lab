# 文档构建(仅当 QTWL_BUILD_DOCS=ON 时进入本目录)。
# Doxygen 是可选依赖:找不到时给出提示并跳过,不让配置失败。
find_package(Doxygen)
if(NOT DOXYGEN_FOUND)
    message(WARNING "未找到 Doxygen,跳过 docs target(brew install doxygen 后重新配置即可)")
    return()
endif()

set(DOXYGEN_EXTRACT_ALL YES)
set(DOXYGEN_GENERATE_HTML YES)
set(DOXYGEN_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
set(DOXYGEN_USE_MDFILE_AS_MAINPAGE "${PROJECT_SOURCE_DIR}/README.md")

# doxygen_add_docs 会生成 Doxyfile 并创建同名 target:cmake --build ... --target docs
doxygen_add_docs(docs
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/README.md"
    COMMENT "生成 Doxygen HTML 文档")
