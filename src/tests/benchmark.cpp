#include <iostream>
#include <random>
#include <algorithm>
#include "order_book.hpp"
#include <chrono>

int main() {
    using Clock = std::chrono::steady_clock;
    const int numSamples = 10000;

    for (int bookSize : {100, 1000, 10000}) {
        OrderBook book;
        std::mt19937 rng(42);
        std::uniform_int_distribution<int> offset(1, 50);

        for (int i = 0; i < bookSize / 2; ++i) {
            book.addOrder({OrderType::BUY, 100.0 - offset(rng), 10, 0, 0});
            book.addOrder({OrderType::SELL, 100.0 + offset(rng), 10, 0, 0});
        }
        
        std::vector<std::chrono::duration<double, std::nano>> durations;
        durations.reserve(numSamples);

        for (int i = 0; i < numSamples; ++i) {
            Order order;
            if (i%2 == 0) {
                order = {OrderType::BUY, 100.0 - offset(rng), 10, 0, 0};
            }
            else {
                order = {OrderType::SELL, 100.0 + offset(rng), 10, 0, 0};
            }
            auto start = Clock::now();
            AddResult result = book.addOrder(order);
            auto end = Clock::now();

            durations.push_back(end - start);
            book.cancelOrder(result.orderId); 
        }

        std::sort(durations.begin(), durations.end());
        std::cout << "Book size " << bookSize
          << " | median " << durations[numSamples / 2].count() << " ns"
          << " | p99 " << durations[numSamples * 99 / 100].count() << " ns\n";
    }
}