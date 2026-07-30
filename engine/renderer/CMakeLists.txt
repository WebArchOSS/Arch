# The display list (src/display_list.cpp) is backend-agnostic and needs
# no GPU or display server, so it's real. The four backends below still
# need one; see their READMEs.
add_library(arch_renderer STATIC
    src/display_list.cpp
)
target_include_directories(arch_renderer PUBLIC include)

# All four backends are wired in for now; picking the right one per platform
# is a decision for when each backend has real source behind it.
add_subdirectory(gl)
add_subdirectory(vulkan)
add_subdirectory(metal)
add_subdirectory(d3d)
