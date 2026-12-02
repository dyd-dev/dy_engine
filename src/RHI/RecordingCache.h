#pragma once
#include "dyf/RHI/IDevice.h"
#include "dyf/RHI/ICommandList.h"
#include "InlineConstantCoverage.h"
#include <array>
#include <memory>
#include <vector>

namespace dyf::RHI
{
    // Always present opaque command-list storage for recording.
    struct ICommandList::RecordingCache
    {
        Detail::InlineConstantCoverage inlineConstants;
        // Opaque storage also holds lookup ownership for caller-managed workers.
        // Ordinary entries share the device cache; only borrowed image generations
        // are captured per list. Close discards unused owners promptly.
        std::shared_ptr<const IDevice::RecordingResources> resourceLookup;
        struct BorrowedResource
        {
            const void* handle=nullptr;
            std::shared_ptr<IDevice::ResourceRecord> resource;
            uint64_t generation=0;
        };
        std::vector<BorrowedResource> borrowedLookup;
        void ClearRecordingLookup() noexcept {resourceLookup.reset();borrowedLookup.clear();}
        // Exact hits only skip the lookup in the owning reference containers.
        // Collisions replace a hint; they never establish resource ownership.
        std::array<const void*,16> recentTrackedHandles={};
        const void*& TrackedHandleSlot(const void* handle) noexcept
        {
            const auto address=reinterpret_cast<uintptr_t>(handle);
            return recentTrackedHandles[((address>>3)^(address>>11))&(recentTrackedHandles.size()-1)];
        }
        void ClearTrackedHandles() noexcept {recentTrackedHandles={};}
        // A small exact cache avoids tree searches for the VB/IB states that
        // Bind and Draw repeatedly require between barriers.
        struct RecentState
        {
            uintptr_t resource=0;
            uint32_t mip=0,layer=0;
            ResourceState state=ResourceState::Undefined;
        };
        std::array<RecentState,8> recentStates={};
        uint32_t recentStateCount=0,recentStateNext=0;
        void ClearRecentStates() noexcept {recentStateCount=recentStateNext=0;}
    };
}
