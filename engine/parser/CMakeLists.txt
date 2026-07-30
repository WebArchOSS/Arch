add_library(arch_parser STATIC
    src/tokenizer.cpp
)
target_include_directories(arch_parser PUBLIC include)

add_executable(archhtml_tokenize tools/tokenize_main.cpp)
target_link_libraries(archhtml_tokenize PRIVATE arch_parser)
