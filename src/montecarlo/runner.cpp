#include "eurosim/montecarlo/runner.hpp"

#include "eurosim/core/rng.hpp"

#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

namespace eurosim::montecarlo {

namespace {

[[nodiscard]] int resolveThreadCount(int requested) {
    if (requested > 0) {
        return requested;
    }
    return std::max(1, static_cast<int>(std::thread::hardware_concurrency()));
}

}  // namespace

Runner::Runner(const core::ITournament& tournament, RunnerOptions options)
    : tournament_(tournament), options_(options) {
    assert(options_.runs >= 1);
    assert(options_.chunkSize >= 1);
    assert(options_.threads >= 0);
}

Stats Runner::run(const core::FixedResults& fixed) const {
    tournament_.validate(fixed);

    const std::int64_t runs = options_.runs;
    const std::int64_t chunkSize = options_.chunkSize;
    const std::int64_t chunkCount = (runs + chunkSize - 1) / chunkSize;
    const auto workerCount = static_cast<std::int64_t>(resolveThreadCount(options_.threads));

    std::vector<Stats> perChunk(static_cast<std::size_t>(chunkCount));
    std::atomic<std::int64_t> nextChunk{0};
    std::atomic<bool> failed{false};
    std::exception_ptr firstError;
    std::mutex errorMutex;

    auto worker = [&] {
        while (!failed) {
            const std::int64_t chunk = nextChunk++;
            if (chunk >= chunkCount) {
                return;
            }
            try {
                core::Rng rng(core::chunkSeed(options_.seed, static_cast<std::uint64_t>(chunk)));
                const std::int64_t chunkRuns = std::min(chunkSize, runs - chunk * chunkSize);
                Stats& stats = perChunk[static_cast<std::size_t>(chunk)];
                for (std::int64_t i = 0; i < chunkRuns; ++i) {
                    stats.record(tournament_.run(fixed, rng));
                }
            } catch (...) {
                const std::scoped_lock lock(errorMutex);
                if (!firstError) {
                    firstError = std::current_exception();
                }
                failed = true;
                return;
            }
        }
    };

    {
        std::vector<std::jthread> workers;
        const std::int64_t threadCount = std::min(workerCount, chunkCount);
        workers.reserve(static_cast<std::size_t>(threadCount));
        for (std::int64_t t = 0; t < threadCount; ++t) {
            workers.emplace_back(worker);
        }
    }  // std::jthread joins on destruction

    if (firstError) {
        std::rethrow_exception(firstError);
    }

    // Sum in chunk order; together with per-chunk seeds this makes the result thread-count
    // independent.
    Stats total;
    for (const Stats& stats : perChunk) {
        total.merge(stats);
    }
    return total;
}

}  // namespace eurosim::montecarlo
