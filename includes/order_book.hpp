#include <vector>
#include <map>
#include <list>
#include <unordered_map>
#include <functional>
#pragma once

enum class OrderType {
    BUY,
    SELL
};

struct Order {
    OrderType type;
    double price;
    int quantity;
    int id;
    int sequence;
};

struct Trade {
    double price;
    int quantity;
};

struct AddResult {
    int orderId;
    std::vector<Trade> trades;
};

struct Location {
    OrderType side;
    double price;
    std::list<Order>::iterator it;
};

class OrderBook {
public:
    OrderBook() = default;
    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;
    std::vector<Trade> matchOrders();
    AddResult addOrder(const Order& order);
    void cancelOrder(int orderId);
    std::vector<Trade> amendOrder(int orderId, double newPrice, int newQuantity);
private:
    std::map<double, std::list<Order>, std::greater<double>> bids;
    std::map<double, std::list<Order>> asks;
    std::unordered_map<int, Location> index;
    int nextOrderId = 1;
    int nextSequence = 1;
    void insertOrder(const Order&);
    void removeOrder(int orderId);
};