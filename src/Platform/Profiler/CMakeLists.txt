# Targets.
add_library(dy_profiler STATIC)
add_library(dyf::Profiler ALIAS dy_profiler)

# Sources.
target_sources(dy_profiler PRIVATE Profiler.cpp)

# Library dependencies.
target_link_libraries(dy_profiler PUBLIC dy_engine_options Threads::Threads)

# Include paths.
target_include_directories(dy_profiler PRIVATE "${PROJECT_SOURCE_DIR}/src")
