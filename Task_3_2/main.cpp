#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <random>
#include <memory>

template<typename T>
class Account {
public:
    T balance;
    std::mutex mtx;
    explicit Account(T initial) : balance(initial) {}
    T get_balance() { return balance; }
    void deposit(T amount) { balance += amount; }
    void withdraw(T amount) { balance -= amount; }
};

template<typename T>
class Bank {
    std::vector<std::unique_ptr<Account<T>>> accounts;
    std::mutex global_mtx;
    std::condition_variable cv;
    std::mutex cout_mtx;

public:
    explicit Bank(const std::vector<T>& balances) {
        for (auto b : balances) {
            accounts.push_back(std::make_unique<Account<T>>(b));
        }
    }

    void transfer(int from, int to, T amount) {
        if (from == to) return;
        Account<T>& a_from = *accounts[from];
        Account<T>& a_to = *accounts[to];

        std::unique_lock<std::mutex> lock_from(a_from.mtx, std::defer_lock);
        std::unique_lock<std::mutex> lock_to(a_to.mtx, std::defer_lock);
        std::lock(lock_from, lock_to);

        while (a_from.balance < amount) {
            cv.wait(lock_from, [&] { return a_from.balance >= amount; });
        }
        a_from.withdraw(amount);
        a_to.deposit(amount);
        {
            std::lock_guard lock(cout_mtx);
            std::cout << "Thread " << std::this_thread::get_id()
                      << " transferred " << amount << " from " << from << " to " << to
                      << ". New balances: " << a_from.balance << " | " << a_to.balance << std::endl;
        }
        cv.notify_all();
    }

    T total_balance() {
        T sum = 0;
        for (auto& acc : accounts) {
            std::lock_guard<std::mutex> lock(acc->mtx);
            sum += acc->balance;
        }
        return sum;
    }
};

int main() {
    const std::vector<int> init_balances = {1000, 500, 2000, 300};
    Bank<int> bank(init_balances);
    const int initial_total = bank.total_balance();
    std::cout << "Initial total: " << initial_total << std::endl;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis_amount(1, 100);
    std::uniform_int_distribution<> dis_account(0, 3);

    const int num_transfers = 20;
    for (int i = 0; i < num_transfers; ++i) {
        std::thread t([&]() {
            const int from = dis_account(gen);
            int to = dis_account(gen);
            while (from == to) to = dis_account(gen);
            const int amount = dis_amount(gen);
            bank.transfer(from, to, amount);
        });
        t.detach();
    }

    std::this_thread::sleep_for(std::chrono::seconds(2));
    const int final_total = bank.total_balance();
    std::cout << "Final total: " << final_total << std::endl;
    return 0;
}