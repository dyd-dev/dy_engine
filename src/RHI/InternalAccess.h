#pragma once
#include "dyf/RHI/ICommandList.h"

namespace dyf { class Renderer; }

namespace dyf::RHI
{
    // Narrow private access for engine internals without a public API.
    struct InternalAccess
    {
        static bool HasRecordedWork(const ICommandList& commands) noexcept { return !commands.m_commands.empty(); }
        static bool GetCurrentNoAreaProof(const dyf::Renderer&,BufferHandle lights) noexcept;
    };
}
