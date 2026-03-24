#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>

template<typename T>
class ParallelSum {
    std::vector<T> data;
    size_t num_threads;
    T total_sum;
    std::mutex mtx;
    std::condition_variable cv;
    size_t finished_threads;

public:
    ParallelSum(const std::vector<T> &d, const size_t &n) : data(d), num_threads(n), total_sum(0), finished_threads(0) {
    }
    T compute_sum() {
        if (data.empty()) {
            return 0;
        }
        size_t segment_size = data.size() / num_threads;
        if (segment_size == 0) {
            segment_size = 1;
        }
        for (size_t i = 0; i < num_threads; ++i) {
            size_t start = i * segment_size;
            size_t end = (i == num_threads - 1) ? data.size() : (i + 1) * segment_size;
            std::thread t([this, start, end]() {
                T segment_sum = 0;
                for (size_t j = start; j < end; ++j) {
                    segment_sum += data[j];
                    std::this_thread::yield();
                }
                {
                    std::lock_guard lock(mtx);
                    total_sum += segment_sum;
                    std::cout << "Thread " << std::this_thread::get_id()
                            << " summed segment [" << start << ", " << end << ") = " << segment_sum << std::endl;
                }
                {
                    std::lock_guard lock(mtx);
                    ++finished_threads;
                }
                cv.notify_one();
            });
            t.detach();
        }

        std::unique_lock lock(mtx);
        cv.wait(lock, [this] { return finished_threads == num_threads; });
        return total_sum;
    }
};

int main() {
    const std::vector<int> data(1000000, 1);
    ParallelSum<int> ps(data, std::thread::hardware_concurrency());
    const int sum = ps.compute_sum();
    std::cout << "Total sum: " << sum << std::endl;
    return 0;
}
