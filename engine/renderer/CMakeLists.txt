# All four backends are wired in for now; picking the right one per platform
# is a decision for when each backend has real source behind it.
add_subdirectory(gl)
add_subdirectory(vulkan)
add_subdirectory(metal)
add_subdirectory(d3d)
