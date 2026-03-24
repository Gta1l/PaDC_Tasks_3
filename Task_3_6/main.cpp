#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>

template<typename T>
class MatrixProcessor {
    std::vector<std::vector<T> > matrix;
    size_t rows, cols;
    size_t num_threads;
    std::mutex mtx;
    std::condition_variable cv;
    size_t finished_threads;
    std::mutex cout_mtx;

public:
    MatrixProcessor(const std::vector<std::vector<T> > &m, const size_t &n_threads)
        : matrix(m), rows(m.size()), cols(m[0].size()), num_threads(n_threads), finished_threads(0) {
    }

    void apply(const std::function<T(T)> &func) {
        if (rows == 0 || cols == 0) return;
        const size_t total = rows * cols;
        size_t segment = total / num_threads;
        if (segment == 0) {
            segment = 1;
        }

        for (size_t t = 0; t < num_threads; ++t) {
            size_t start = t * segment;
            size_t end = (t == num_threads - 1) ? total : (t + 1) * segment;
            std::thread th([this, start, end, func]() {
                {
                    std::lock_guard<std::mutex> lock(cout_mtx);
                    std::cout << "Thread " << std::this_thread::get_id()
                            << " started processing [" << start << ", " << end << ")" << std::endl;
                }
                for (size_t idx = start; idx < end; ++idx) {
                    size_t i = idx / cols;
                    size_t j = idx % cols;
                    matrix[i][j] = func(matrix[i][j]);
                    std::this_thread::yield();
                }
                {
                    std::lock_guard<std::mutex> lock(cout_mtx);
                    std::cout << "Thread " << std::this_thread::get_id()
                            << " finished segment" << std::endl;
                }
                {
                    std::lock_guard<std::mutex> lock(mtx);
                    ++finished_threads;
                }
                cv.notify_one();
            });
            th.detach();
        }

        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this] { return finished_threads == num_threads; });
    }

    void print() const {
        for (const auto &row: matrix) {
            for (const auto &val: row) {
                std::cout << val << " ";
            }
            std::cout << std::endl;
        }
    }
};

int main() {
    std::vector<std::vector<int>> mat;
    for (int i = 0; i < 10; ++i) {
        std::vector<int> vec;
        for (int j = 0; j < 10; ++j) {
            vec.push_back(i*j);
        }
        mat.push_back(vec);
    }
    MatrixProcessor<int> mp(mat, 3);
    mp.print();
    mp.apply([](const int x) { return x * x; });
    mp.print();
    return 0;
}
