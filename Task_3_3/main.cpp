#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <random>

class BoundedBuffer {

    std::queue<int> buffer;
    size_t capacity;
    std::mutex mtx;
    std::condition_variable not_full;
    std::condition_variable not_empty;
    std::mutex cout_mtx;
    bool done;

public:
    explicit BoundedBuffer(const size_t cap) : capacity(cap), done(false) {}

    void produce(const int &item) {
        {
            std::unique_lock lock(mtx);
            not_full.wait(lock, [this] { return buffer.size() < capacity; });
            buffer.push(item);
        }
        {
            std::lock_guard lock(cout_mtx);
            std::cout << "Producer " << std::this_thread::get_id()
                      << " produced " << item << std::endl;
        }
        not_empty.notify_one();
    }

    int consume() {
        int item;
        {
            std::unique_lock lock(mtx);
            not_empty.wait(lock, [this] { return !buffer.empty() || done; });
            if (buffer.empty() && done) {
                return -1;
            };
            item = buffer.front();
            buffer.pop();
        }
        {
            std::lock_guard lock(cout_mtx);
            std::cout << "Consumer " << std::this_thread::get_id()
                      << " consumed " << item << std::endl;
        }
        not_full.notify_one();
        return item;
    }

    void finish() {
        {
            std::lock_guard lock(mtx);
            done = true;
        }
        not_empty.notify_all();
    }
};

int main() {
    constexpr size_t buffer_size = 5;
    constexpr int num_producers = 3;
    constexpr int num_consumers = 3;
    constexpr int items_per_producer = 10;

    BoundedBuffer buffer(buffer_size);

    std::vector<std::thread> producers;
    for (int i = 0; i < num_producers; ++i) {
        producers.emplace_back([&buffer, i]() {
            for (int j = 0; j < items_per_producer; ++j) {
                buffer.produce(i * 100 + j);
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });
    }

    std::vector<std::thread> consumers;
    for (int i = 0; i < num_consumers; ++i) {
        consumers.emplace_back([&buffer]() {
            int consumed = 0;
            while (true) {
                const int item = buffer.consume();
                if (item == -1) {
                    break;
                }
                ++consumed;
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
        });
    }

    for (auto& t : producers) {
        t.join();
    }
    buffer.finish();
    for (auto& t : consumers) {
        t.join();
    }

    std::cout << "All producers done, all consumers finished." << std::endl;
    return 0;
}