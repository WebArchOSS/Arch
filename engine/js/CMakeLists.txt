add_library(arch_js STATIC
    src/lexer.cpp
)
target_include_directories(arch_js PUBLIC include)

add_executable(archjs_lex tools/lex_main.cpp)
target_link_libraries(archjs_lex PRIVATE arch_js)
