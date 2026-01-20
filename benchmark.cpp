#include <iostream>
#include <vector>
#include <random>
#include <string>
#include <list>
#include <unordered_map>
#include <chrono>
#include <iomanip>
#include "S3FIFOCache.hpp"
#include "LRUCache.hpp"

// 倾斜工作负载
std::vector<int> generate_skewed_workload(int num_ops, int num_keys) {
    std::vector<int> ops;
    std::mt19937 gen(42);
    int hot_keys = num_keys * 0.2;
    std::uniform_int_distribution<> hot_dist(0, hot_keys);
    std::uniform_int_distribution<> rand_dist(0, 100);

    int next_unique_key = num_keys + 1;

    for (int i = 0; i < num_ops; ++i) {
        if (rand_dist(gen) < 80) {
            ops.push_back(hot_dist(gen));
        } else {
            // 一个全新的 Key
            ops.push_back(next_unique_key++);
        }
    }
    return ops;
}

// 随机工作负载
std::vector<int> generate_random_workload(int num_ops, int num_keys) {
    std::vector<int> ops;
    std::mt19937 gen(43);
    std::uniform_int_distribution<> dist(0, num_keys);
    for (int i = 0; i < num_ops; ++i) {
        ops.push_back(dist(gen));
    }
    return ops;
}

// 周期性工作负载
std::vector<int> generate_periodic_workload(int num_ops, int period) {
    std::vector<int> ops;
    for (int i = 0; i < num_ops; ++i) {
        ops.push_back(i % period);
    }
    return ops;
}

void run_benchmark(const std::string& name, const std::vector<int>& workload, int cache_size) {
    int num_ops = workload.size();
    std::cout << "\n===== Workload: " << name << " =====" << std::endl;

    // LRU
    {
        LRUCache<int, int> lru(cache_size);
        long long hits = 0;
        auto start = std::chrono::high_resolution_clock::now();
        for (int key : workload) {
            if (lru.Get(key))
                hits++;
            else
                lru.Put(key, key);
        }
        auto end = std::chrono::high_resolution_clock::now();
        double duration = std::chrono::duration<double>(end - start).count();
        std::cout << "LRU    | Miss Ratio: " << std::fixed << std::setprecision(2)
                  << (double)(num_ops - hits) / num_ops * 100.0 << "% | Throughput: " << (long long)(num_ops / duration)
                  << " req/s" << std::endl;
    }

    // S3FIFO
    {
        S3FIFOCache<int, int> s3fifo(cache_size);
        long long hits = 0;
        auto start = std::chrono::high_resolution_clock::now();
        for (int key : workload) {
            if (s3fifo.Get(key))
                hits++;
            else
                s3fifo.Put(key, key);
        }
        auto end = std::chrono::high_resolution_clock::now();
        double duration = std::chrono::duration<double>(end - start).count();
        std::cout << "S3FIFO | Miss Ratio: " << std::fixed << std::setprecision(2)
                  << (double)(num_ops - hits) / num_ops * 100.0 << "% | Throughput: " << (long long)(num_ops / duration)
                  << " req/s" << std::endl;
    }
}

int main() {
    const int CACHE_SIZE = 1000;
    const int NUM_KEYS = 10000;
    const int NUM_OPS = 1000000;

    std::cout << "Hyperparameters: Cache Size = " << CACHE_SIZE << ", Ops = " << NUM_OPS << std::endl;

    run_benchmark("Skewed", generate_skewed_workload(NUM_OPS, NUM_KEYS), CACHE_SIZE);
    run_benchmark("Random", generate_random_workload(NUM_OPS, NUM_KEYS), CACHE_SIZE);
    run_benchmark("Periodic", generate_periodic_workload(NUM_OPS, CACHE_SIZE * 1.2), CACHE_SIZE);

    return 0;
}