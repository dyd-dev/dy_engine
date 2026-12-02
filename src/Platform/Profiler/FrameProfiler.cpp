#include "FrameProfiler.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace dyf::Platform
{
	FrameProfiler::FrameProfiler(RHI::IDevice& owner) : device(owner)
	{
	}

	FrameProfiler::~FrameProfiler() { ResetGpuQueries(); }

	void FrameProfiler::ResetGpuQueries() noexcept
	{
		for(const auto& sample : pending)
		{
			device.DestroyTimestampQuery(sample.query);
			device.DestroyTimestampQuery(sample.start);
		}
		for(const auto& query : availableQueries) device.DestroyTimestampQuery(query.first);

		pending.clear();
		availableQueries.clear();
	}

	void FrameProfiler::SubmitGpuSample(GpuSample&& sample)
	{
		pending.push_back(std::move(sample));
	}

	double FrameProfiler::TakeAcquireWait() noexcept
	{
		const double result = pendingAcquireMilliseconds;
		pendingAcquireMilliseconds = 0;
		return result;
	}

	bool FrameProfiler::RecordFrame(ProfilerTimingSample sample)
	{
		const auto now = NowNs();
		sample.frameMilliseconds = previous ? Milliseconds(previous, now) : 0;
		previous = now;
#ifdef DY_PROFILER_TRACING_ENABLED
		PublishFrameSample(sample);
#endif
		if(!profiler.AddSample(sample)) return false;
		snapshot = profiler.GetSnapshot();

		snapshot.gpuTimingSupported = device.Supports(RHI::Feature::TimestampQuery) &&
			device.GetTimestampValidBits() > 0 && device.GetTimestampPeriodNanoseconds() > 0;
		const auto counters = device.GetResourceAllocationCounters();
		snapshot.liveResources = { counters.buffers.live, counters.textures.live, counters.pipelines.live };
#ifdef DY_PROFILER_TRACING_ENABLED
		PublishSnapshot(snapshot);
#endif
		return true;
	}

	RHI::TimestampQueryHandle FrameProfiler::AcquireQuery(uint32_t count)
	{
		const auto bits = device.GetTimestampValidBits();
		const auto period = device.GetTimestampPeriodNanoseconds();
		if(!device.Supports(RHI::Feature::TimestampQuery) || !bits || bits > 64 || !std::isfinite(period) || period <= 0 ||
			pending.size() > device.GetDesc().maxFramesInFlight + 1)
			return nullptr;

		for(auto it = availableQueries.begin(); it != availableQueries.end(); ++it)
		{
			if(it->second == count)
			{
				auto* query = it->first;
				availableQueries.erase(it);
				return query;
			}
		}
		return device.CreateTimestampQuery({ count });
	}

	void FrameProfiler::PollGpuSamples()
	{
		while(!pending.empty() && pending.front().completion && device.IsComplete(pending.front().completion))
		{
			struct Completed
			{
				RHI::IDevice& device;
				GpuSample sample;

				~Completed()
				{
					device.DestroyTimestampQuery(sample.query);
					device.DestroyTimestampQuery(sample.start);
				}
			} completed{ device, std::move(pending.front()) };

			pending.pop_front();
			auto& sample = completed.sample;
			const auto count = 2 + 2 * static_cast<uint32_t>(sample.passes.size());
			std::vector<uint64_t> ticks(count);
			uint64_t start = 0;
			const bool valid = device.ReadTimestamps(sample.query, 0, count, ticks.data());
			const bool hasStart = sample.start && device.ReadTimestamps(sample.start, 0, 1, &start);
			const auto bits = device.GetTimestampValidBits();
			const auto mask = bits == 64 ? UINT64_MAX : bits > 0 && bits < 64 ? (uint64_t{ 1 } << bits) - 1 : 0;
			const auto period = device.GetTimestampPeriodNanoseconds();
			if(valid && mask && std::isfinite(period) && period > 0)
			{
				const auto milliseconds = [&](uint64_t begin, uint64_t end)
				{
					return ((end - begin) & mask) * period / 1e6;
				};
				std::vector<ProfilerPassTiming> passes;
				passes.reserve(sample.passes.size());
				for(size_t i = 0; i < sample.passes.size(); ++i)
					passes.push_back({ sample.passes[i], milliseconds(ticks[2 + 2 * i], ticks[3 + 2 * i]), 1 });

#ifdef DY_PROFILER_TRACING_ENABLED
				PublishValue("GPU graph span ms",milliseconds(ticks[0],ticks[1]),true);
				if(hasStart) PublishValue("GPU upload to graph ms",milliseconds(start,ticks[0]),true);
#endif
				profiler.AddGpuSample(hasStart ? milliseconds(start, ticks[1]) : -1.0, passes);
                if(hasStart) PublishGpuTiming({milliseconds(start,ticks[1]),
                    milliseconds(start,ticks[0]),milliseconds(ticks[0],ticks[1])});
			}

			const auto recycle = [&](RHI::TimestampQueryHandle& query, uint32_t slots)
			{
				if(!query) return;
				if(availableQueries.size() < 16) availableQueries.push_back({ query, slots });
				else device.DestroyTimestampQuery(query);
				query = nullptr;
			};
			recycle(sample.query, count);
			recycle(sample.start, 1);
		}
	}
}
