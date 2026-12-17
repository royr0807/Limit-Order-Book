#include <iostream>
#include <random>
#include <algorithm>
#include "order_book.hpp"
#include <chrono>

int main() {
    using Clock = std::chrono::steady_clock;
    const int numSamples = 10000;

    for (int bookSize : {1000, 10000, 1000000}) {
        OrderBook book;
        std::mt19937 rng(42);
        std::uniform_int_distribution<int> offset(1, 50);

        for (int i = 0; i < bookSize / 2; ++i) {
            book.addOrder({OrderType::BUY, 100.0 - offset(rng), 10, 0, 0});
            book.addOrder({OrderType::SELL, 100.0 + offset(rng), 10, 0, 0});
        }
        
        std::vector<std::chrono::duration<double, std::nano>> durations;
        std::vector<std::chrono::duration<double, std::nano>> cancels;
        durations.reserve(numSamples);
        cancels.reserve(numSamples);

        for (int i = 0; i < numSamples; ++i) {
            Order order;
            if (i%2 == 0) {
                order = {OrderType::BUY, 100.0 - offset(rng), 10, 0, 0};
            }
            else {
                order = {OrderType::SELL, 100.0 + offset(rng), 10, 0, 0};
            }
            auto startAdd = Clock::now();
            AddResult result = book.addOrder(order);
            auto endAdd = Clock::now();

            durations.push_back(endAdd - startAdd);

            auto startCancel = Clock::now();
            book.cancelOrder(result.orderId);
            auto endCancel = Clock::now();
            
            cancels.push_back(endCancel - startCancel);
        }

        std::sort(durations.begin(), durations.end());
        std::sort(cancels.begin(), cancels.end());
        std::cout << "Book size " << bookSize
          << " (adding) | median " << durations[numSamples / 2].count() << " ns"
          << " | p99 " << durations[numSamples * 99 / 100].count() << " ns\n";
        std::cout << "Book size " << bookSize
          << " (canceling) | median " << cancels[numSamples / 2].count() << " ns"
          << " | p99 " << cancels[numSamples * 99 / 100].count() << " ns\n";
        
    }
}