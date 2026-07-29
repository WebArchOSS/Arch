add_library(arch_network STATIC
    src/url.cpp
    src/http_message.cpp
)
target_include_directories(arch_network PUBLIC include)
