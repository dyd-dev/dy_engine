add_library(dy_shader_compiler STATIC EXCLUDE_FROM_ALL ShaderCompiler.cpp)
add_library(dyf::ShaderCompiler ALIAS dy_shader_compiler)

target_link_libraries(dy_shader_compiler PUBLIC dy_engine_options)

# Keep third-party options local and embed its objects in the extension archive.
# Consumers need neither glslang archives/headers nor this CMake project.
function(dy_build_shader_compiler)
    set(BUILD_SHARED_LIBS OFF)
    set(BUILD_EXTERNAL OFF)
    set(ENABLE_SPIRV ON)
    set(ENABLE_OPT OFF)
    set(ENABLE_HLSL OFF)
    set(ENABLE_GLSLANG_BINARIES OFF)
    set(ENABLE_SPVREMAPPER OFF)
    set(ENABLE_PCH OFF)
    set(GLSLANG_TESTS OFF)
    set(GLSLANG_ENABLE_INSTALL OFF)
    FetchContent_Declare(dy_glslang
        GIT_REPOSITORY "https://github.com/KhronosGroup/glslang.git"
        GIT_TAG "15.1.0"
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(dy_glslang)
    target_sources(dy_shader_compiler PRIVATE
        $<TARGET_OBJECTS:glslang>
        $<TARGET_OBJECTS:glslang-default-resource-limits>)
    target_include_directories(dy_shader_compiler SYSTEM PRIVATE "${dy_glslang_SOURCE_DIR}")
endfunction()
dy_build_shader_compiler()
