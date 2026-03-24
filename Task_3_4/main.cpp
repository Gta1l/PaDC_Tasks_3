#include <iostream>
#include <fstream>
#include <thread>
#include <mutex>
#include <string>
#include <vector>

template<typename T>
class Logger {

    std::ofstream log_file;
    std::mutex file_mtx;
    std::mutex cout_mtx;

public:
    Logger(const std::string& filename) : log_file(filename, std::ios::app) {}
    ~Logger() { if (log_file.is_open()) log_file.close(); }

    void log(const T& message) {
        {
            std::lock_guard lock(cout_mtx);
            std::cout << "Thread " << std::this_thread::get_id() << ": " << message << std::endl;
        }
        {
            std::lock_guard lock(file_mtx);
            log_file << "Thread " << std::this_thread::get_id() << ": " << message << std::endl;
        }
        std::this_thread::yield();
    }
};

int main() {
    Logger<std::string> logger("log.txt");
    std::vector<std::thread> threads;
    for (int i = 0; i < 5; ++i) {
        threads.emplace_back([&logger, i]() {
            logger.log("Message from thread " + std::to_string(i));
        });
    }
    for (auto& t : threads) t.join();
    return 0;
}