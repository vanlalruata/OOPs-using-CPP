#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>
#include <future>
#include <chrono>
#include <atomic>

// =============================================================================
// MCA Level Problem: Thread Pool Implementation with Work Stealing
// Problem: Implement a high-performance thread pool with work-stealing queues
// =============================================================================

class ThreadPool {
    struct Worker {
        std::thread thread;
        std::queue<std::function<void()>> localQueue;
        std::mutex queueMutex;
        std::condition_variable cv;
        std::atomic<bool> running{true};
        ThreadPool* pool;
        size_t id;
        
        Worker(ThreadPool* p, size_t i) : pool(p), id(i) {
            thread = std::thread(&Worker::run, this);
        }
        
        void run() {
            while (running) {
                std::function<void()> task;
                
                // Try local queue first
                {
                    std::unique_lock<std::mutex> lock(queueMutex);
                    cv.wait_for(lock, std::chrono::milliseconds(10), [this] { 
                        return !localQueue.empty() || !running; 
                    });
                    if (!localQueue.empty()) {
                        task = std::move(localQueue.front());
                        localQueue.pop();
                    }
                }
                
                // Work stealing from other workers
                if (!task && pool) {
                    task = pool->stealWork(id);
                }
                
                // Global queue fallback
                if (!task && pool) {
                    task = pool->getGlobalWork();
                }
                
                if (task) {
                    task();
                }
            }
        }
        
        void pushLocal(std::function<void()>&& task) {
            std::lock_guard<std::mutex> lock(queueMutex);
            localQueue.push(std::move(task));
            cv.notify_one();
        }
        
        bool trySteal(std::function<void()>& task) {
            std::lock_guard<std::mutex> lock(queueMutex);
            if (!localQueue.empty()) {
                task = std::move(localQueue.front());
                localQueue.pop();
                return true;
            }
            return false;
        }
        
        ~Worker() {
            running = false;
            cv.notify_all();
            if (thread.joinable()) thread.join();
        }
    };
    
    std::vector<std::unique_ptr<Worker>> workers;
    std::queue<std::function<void()>> globalQueue;
    std::mutex globalMutex;
    std::condition_variable globalCv;
    std::atomic<size_t> nextWorker{0};
    std::atomic<bool> shutdown{false};
    
public:
    explicit ThreadPool(size_t numThreads = std::thread::hardware_concurrency()) {
        for (size_t i = 0; i < numThreads; ++i) {
            workers.emplace_back(std::make_unique<Worker>(this, i));
        }
    }
    
    template<typename F, typename... Args>
    auto enqueue(F&& f, Args&&... args) 
        -> std::future<decltype(f(args...))> {
        using ReturnType = decltype(f(args...));
        auto task = std::make_shared<std::packaged_task<ReturnType()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );
        
        std::future<ReturnType> future = task->get_future();
        
        {
            std::lock_guard<std::mutex> lock(globalMutex);
            if (shutdown) throw std::runtime_error("Thread pool shutdown");
            globalQueue.emplace([task]() { (*task)(); });
        }
        globalCv.notify_one();
        return future;
    }
    
    std::function<void()> getGlobalWork() {
        std::unique_lock<std::mutex> lock(globalMutex);
        globalCv.wait_for(lock, std::chrono::milliseconds(1), [this] { 
            return !globalQueue.empty() || shutdown; 
        });
        if (!globalQueue.empty()) {
            auto task = std::move(globalQueue.front());
            globalQueue.pop();
            return task;
        }
        return nullptr;
    }
    
    std::function<void()> stealWork(size_t excludeId) {
        size_t start = (nextWorker++) % workers.size();
        for (size_t i = 0; i < workers.size(); ++i) {
            size_t idx = (start + i) % workers.size();
            if (idx != excludeId && workers[idx]->trySteal(task)) {
                return task;
            }
        }
        return nullptr;
    }
    
    ~ThreadPool() {
        shutdown = true;
        globalCv.notify_all();
        for (auto& w : workers) w.reset();
    }
};

// ---------- Demo: Parallel Matrix Multiplication ----------
void parallelMatrixMultiply(const std::vector<std::vector<double>>& A,
                            const std::vector<std::vector<double>>& B,
                            std::vector<std::vector<double>>& C,
                            ThreadPool& pool) {
    size_t n = A.size();
    std::vector<std::future<void>> futures;
    
    for (size_t i = 0; i < n; ++i) {
        futures.push_back(pool.enqueue([&, i]() {
            for (size_t j = 0; j < n; ++j) {
                double sum = 0;
                for (size_t k = 0; k < n; ++k) {
                    sum += A[i][k] * B[k][j];
                }
                C[i][j] = sum;
            }
        }));
    }
    
    for (auto& f : futures) f.wait();
}

int main() {
    std::cout << "=== MCA Level: Thread Pool with Work Stealing ===\n\n";
    
    ThreadPool pool(4);
    
    // Test 1: Simple tasks
    std::cout << "--- Test 1: Parallel Tasks ---\n";
    auto f1 = pool.enqueue([]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        return 42;
    });
    auto f2 = pool.enqueue([]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        return 24;
    });
    std::cout << "Results: " << f1.get() << ", " << f2.get() << "\n\n";
    
    // Test 2: Matrix multiplication
    std::cout << "--- Test 2: Matrix Multiplication (4x4) ---\n";
    std::vector<std::vector<double>> A = {{1,2,3,4}, {5,6,7,8}, {9,10,11,12}, {13,14,15,16}};
    std::vector<std::vector<double>> B = {{1,0,0,0}, {0,1,0,0}, {0,0,1,0}, {0,0,0,1}};
    std::vector<std::vector<double>> C(4, std::vector<double>(4));
    
    auto start = std::chrono::high_resolution_clock::now();
    parallelMatrixMultiply(A, B, C, pool);
    auto end = std::chrono::high_resolution_clock::now();
    
    std::cout << "Result matrix (should equal A):\n";
    for (const auto& row : C) {
        for (double val : row) std::cout << val << " ";
        std::cout << "\n";
    }
    std::cout << "Time: " << std::chrono::duration_cast<std::chrono::microseconds>(end-start).count() << " µs\n";
    
    std::cout << "\n=== Demo Complete ===\n";
    return 0;
}