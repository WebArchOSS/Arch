add_library(arch_search STATIC
    src/query.cpp
)
target_include_directories(arch_search PUBLIC include)
target_link_libraries(arch_search PUBLIC arch_network)
