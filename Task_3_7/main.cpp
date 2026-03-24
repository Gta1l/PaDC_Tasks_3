#include <iostream>
#include <queue>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <random>

template<typename T>
struct PrioritizedItem {
    T value;
    int priority;
    bool operator<(const PrioritizedItem& other) const {
        return priority < other.priority;
    }
};

template<typename T>
class PriorityQueue {

    std::priority_queue<PrioritizedItem<T>> pq;
    std::mutex mtx;
    std::condition_variable cv;
    std::mutex cout_mtx;
    bool done;

public:
    PriorityQueue() : done(false) {}

    void push(const T& value, int priority) {
        {
            std::lock_guard<std::mutex> lock(mtx);
            pq.push({value, priority});
        }
        {
            std::lock_guard<std::mutex> lock(cout_mtx);
            std::cout << "Producer " << std::this_thread::get_id()
                      << " pushed " << value << " with priority " << priority << std::endl;
        }
        cv.notify_one();
        std::this_thread::yield();
    }

    T pop() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this] { return !pq.empty() || done; });
        if (pq.empty() && done) return T();
        T value = pq.top().value;
        pq.pop();
        {
            std::lock_guard<std::mutex> lock1(cout_mtx);
            std::cout << "Consumer " << std::this_thread::get_id()
                      << " popped " << value << std::endl;
        }
        return value;
    }

    void finish() {
        {
            std::lock_guard<std::mutex> lock(mtx);
            done = true;
        }
        cv.notify_all();
    }
};

int main() {
    PriorityQueue<std::string> pq;

    std::vector<std::thread> producers;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis_priority(1, 5);
    std::uniform_int_distribution<> dis_wait(0, 100);

    constexpr int num_items = 10;
    for (int i = 0; i < num_items; ++i) {
        producers.emplace_back([&pq, i, &dis_priority, &gen, &dis_wait]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(dis_wait(gen)));
            pq.push("Task " + std::to_string(i), dis_priority(gen));
        });
    }

    std::thread consumer([&pq, num_items]() {
        for (int i = 0; i < num_items; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            pq.pop();
        }
    });

    for (auto& t : producers) t.join();
    pq.finish();
    consumer.join();

    std::cout << "All done." << std::endl;
    return 0;
}