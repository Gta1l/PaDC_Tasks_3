#include <iostream>
#include <map>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <random>

template<typename Key, typename Value>
class Cache {
    std::map<Key, Value> data;
    std::mutex mtx;
    std::condition_variable cv;
    std::mutex cout_mtx;

public:
    void set(const Key &key, const Value &value) {
        {
            std::lock_guard<std::mutex> lock(mtx);
            data[key] = value;
        }
        {
            std::lock_guard<std::mutex> lock(cout_mtx);
            std::cout << "Thread " << std::this_thread::get_id()
                    << " set " << key << " = " << value << std::endl;
        }
        cv.notify_all();
        std::this_thread::yield();
    }

    Value get(const Key &key) {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this, &key] { return data.contains(key); });
        Value val = data[key];
        {
            std::lock_guard<std::mutex> lock_cout(cout_mtx);
            std::cout << "Thread " << std::this_thread::get_id()
                    << " got " << key << " = " << val << std::endl;
        }
        return val;
    }

    void print_all() {
        std::lock_guard<std::mutex> lock(mtx);
        std::lock_guard<std::mutex> lock_cout(cout_mtx);
        std::cout << "Cache contents:" << std::endl;
        for (const auto &[k, v]: data) {
            std::cout << "  " << k << " -> " << v << std::endl;
        }
    }
};

int main() {
    Cache<int, std::string> cache;
    std::thread producer([&]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        cache.set(1, "one");
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        cache.set(2, "two");
    });
    producer.detach();

    std::thread consumer1([&]() { cache.get(1); });
    std::thread consumer2([&]() { cache.get(2); });
    consumer1.join();
    consumer2.join();

    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    cache.print_all();
    return 0;
}
