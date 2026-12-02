#pragma once

#include "dyf/Platform/Profiler.h"
#include "dyf/RHI/IDevice.h"
#include "dyf/RHI/ICommandList.h"
#include <deque>
#include <utility>

namespace dyf::Platform
{
	// Owns frame sampling and completed GPU measurements. Renderer only supplies
	// stage boundaries and consumes the published snapshot for presentation.
	class FrameProfiler final
	{
	public:
		explicit FrameProfiler(RHI::IDevice&);
		~FrameProfiler();
		FrameProfiler(const FrameProfiler&) = delete;
		FrameProfiler& operator=(const FrameProfiler&) = delete;

		struct GpuSample
		{
			RHI::TimestampQueryHandle query = nullptr, start = nullptr;
			RHI::FenceHandle completion;
			std::vector<std::string> passes;
		};

		RHI::TimestampQueryHandle AcquireQuery(std::uint32_t count);
		void SubmitGpuSample(GpuSample&&);
		void PollGpuSamples();
		bool RecordFrame(ProfilerTimingSample);
		const ProfilerTimingSnapshot& GetSnapshot() const noexcept { return snapshot; }
		void AddAcquireWait(double milliseconds) noexcept { pendingAcquireMilliseconds += milliseconds; }
		double TakeAcquireWait() noexcept;
		void ResetGpuQueries() noexcept;
		std::size_t PendingGpuSamples() const noexcept { return pending.size(); }

	private:
		RHI::IDevice& device;
		Profiler profiler;
		ProfilerTimingSnapshot snapshot;
		std::uint64_t previous = 0;
		double pendingAcquireMilliseconds = 0;
		std::deque<GpuSample> pending;
		std::vector<std::pair<RHI::TimestampQueryHandle, std::uint32_t>> availableQueries;
	};
}
