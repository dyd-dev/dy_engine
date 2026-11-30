#pragma once

#include "dyf/RHI/Shader.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace dyf::RHI
{
    // GLSL의 main을 entryPoint 이름으로 내보낸다. 입력 문자열은 호출 중에만 참조한다.
    // sourceName은 진단과 상대 #include의 기준 경로이며, includeDirectories는 추가 검색 경로다.
    struct ShaderCompileDesc
    {
        ShaderStage stage = ShaderStage::Unknown;
        std::string_view source;
        const char* entryPoint = "main";
        const char* sourceName = "shader.glsl";
        const char* const* includeDirectories = nullptr;
        uint32_t includeDirectoryCount = 0;
    };

    struct ShaderCompileResult
    {
        // 성공한 SPIR-V를 소유한다. CreateShader 호출이 끝나면 결과를 해제해도 된다.
        std::vector<uint8_t> binary;
        // 실패 이유 또는 성공 시의 경고다. 실패하면 binary는 비어 있다.
        std::string diagnostics;
    };

    // DY_ENABLE_SHADER_COMPILER=ON인 Vulkan 엔진에서 dyf::ShaderCompiler로 제공한다.
    // 기본 대상은 Vulkan 1.0/SPIR-V 1.0이며 Mesh는 Vulkan 1.3/SPIR-V 1.4다.
    [[nodiscard]] ShaderCompileResult CompileShader(const ShaderCompileDesc& desc);
}
