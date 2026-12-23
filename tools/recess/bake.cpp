#include "trace.hpp"
#include <atomic>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <mutex>
#include <numeric>
#include <thread>

using namespace pearl::recess;

static unsigned number(const char* s, unsigned limit) {
    unsigned value = 0;
    auto end = s + std::strlen(s);
    auto result = std::from_chars(s, end, value);
    require(result.ec == std::errc{} && result.ptr == end && value && value <= limit, "invalid option");
    return value;
}

static void run(std::vector<Record>& records, unsigned threads, const std::vector<pearl::Vec3>& rays) {
    // Longest jobs first. Workers never reduce into a common floating point
    // result. The writer retains the original strictly sorted key order.
    std::vector<size_t> jobs(records.size());
    std::iota(jobs.begin(), jobs.end(), 0);
    std::sort(jobs.begin(), jobs.end(), [&](auto a, auto b) {
        return records[a].k.indices > records[b].k.indices;
    });
    std::atomic_size_t next{0};
    std::mutex lock;
    std::exception_ptr failure;
    auto work = [&]() {
        try {
            for (;;) {
                auto index = next.fetch_add(1);
                if (index >= jobs.size()) break;
                auto& record = records[jobs[index]];
                bake(record, rays);
                record.mesh = {};
            }
        } catch (...) {
            next.store(jobs.size());
            std::lock_guard guard(lock);
            failure = std::current_exception();
        }
    };
    {
        std::vector<std::jthread> pool;
        for (unsigned i = 0; i < threads; ++i) pool.emplace_back(work);
    }
    if (failure) std::rethrow_exception(failure);
}

int main(int argc, char** argv) try {
    if (argc < 3 || argc > 5) {
        std::fprintf(stderr, "usage: bake recess.mesh recess.pao [threads 1..64 [even rays 8..512]]\n");
        return 2;
    }
    auto start = std::chrono::steady_clock::now();
    unsigned threads = argc >= 4 ? number(argv[3], 64) :
        std::clamp(std::thread::hardware_concurrency(), 1u, 20u);
    unsigned samples = argc >= 5 ? number(argv[4], 512) : 64;
    require(samples >= 8 && samples%2 == 0, "rays must be even, 8..512");
    auto records = readDump(argv[1]);
    threads = std::min(threads, unsigned(records.size()));
    run(records, threads, hemisphere(samples));
    writeAsset(argv[2], records);
    size_t vertices = 0, triangles = 0, probes = 0, shaded = 0;
    for (auto& r : records) {
        vertices += r.bytes.size();
        triangles += r.k.indices/3;
        probes += r.probes;
        shaded += std::count_if(r.bytes.begin(), r.bytes.end(), [](auto v){ return v < 255; });
    }
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::printf("%zu meshes, %zu vertices, %zu triangles, %zu probes x %u rays, %zu shaded vertices, "
                "%ju bytes, %u threads in %.3f s\n", records.size(), vertices, triangles, probes, samples,
                shaded, std::filesystem::file_size(argv[2]), threads, secs);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "recess bake: %s\n", e.what());
    return 1;
}
