#include "order_book.hpp"
#include <stdexcept>
#include <algorithm>

std::vector<Trade> OrderBook::matchOrders() {
    std::vector<Trade> trades;

    while (!buyOrders.empty() && !sellOrders.empty()) {
        int maxBuyIndex = 0;
        int minSellIndex = 0;
        for (size_t i = 0; i < buyOrders.size(); ++i) {
            if (buyOrders[i].price > buyOrders[maxBuyIndex].price) {
                maxBuyIndex = i;
            }
        }
        for (size_t i = 0; i < sellOrders.size(); ++i) {
            if (sellOrders[i].price < sellOrders[minSellIndex].price) {
                minSellIndex = i;
            }
        }
        if (buyOrders[maxBuyIndex].price < sellOrders[minSellIndex].price) {
            return trades;
        }
        const Order& buy = buyOrders[maxBuyIndex];
        const Order& sell = sellOrders[minSellIndex];
        int fillQuantity = std::min(buy.quantity, sell.quantity);
        double tradePrice = buy.sequence < sell.sequence ? buy.price : sell.price;
        Trade trade{tradePrice, fillQuantity};
        trades.push_back(trade);
        buyOrders[maxBuyIndex].quantity -= fillQuantity;
        sellOrders[minSellIndex].quantity -= fillQuantity;
        if (buyOrders[maxBuyIndex].quantity == 0) buyOrders.erase(buyOrders.begin() + maxBuyIndex);
        if (sellOrders[minSellIndex].quantity == 0) sellOrders.erase(sellOrders.begin() + minSellIndex);
    }

    return trades;
}

AddResult OrderBook::addOrder(const Order& order) {
    if (order.quantity <= 0 || order.price <= 0) {
        throw std::invalid_argument("Order quantity and price must be greater than zero.");
    }
    Order newOrder = order;
    newOrder.id = nextOrderId++;
    newOrder.sequence = nextSequence++;
    if (order.type == OrderType::BUY) {
        buyOrders.push_back(newOrder);
    } else {
        sellOrders.push_back(newOrder);
    }
    return {newOrder.id, matchOrders()};
}

void OrderBook::cancelOrder(int orderId) {
    for (size_t i = 0; i < buyOrders.size(); ++i) {
        if (buyOrders[i].id == orderId) {
            buyOrders.erase(buyOrders.begin() + i);
            return;
        }
    }
    for (size_t i = 0; i < sellOrders.size(); ++i) {
        if (sellOrders[i].id == orderId) {
            sellOrders.erase(sellOrders.begin() + i);
            return;
        }
    }
}

std::vector<Trade> OrderBook::amendOrder(int orderId, double newPrice, int newQuantity) {
    if (newQuantity <= 0 || newPrice <= 0) {
        throw std::invalid_argument("Order quantity and price must be greater than zero.");
    }
    for (auto& order : buyOrders) {
        if (order.id == orderId) {
            if (newPrice == order.price && newQuantity <= order.quantity) {
                order.quantity = newQuantity;
                return matchOrders();
            }
            Order newOrder = order;
            newOrder.price = newPrice;
            newOrder.quantity = newQuantity;
            newOrder.sequence = nextSequence++;
            buyOrders.erase(std::remove_if(buyOrders.begin(), buyOrders.end(),
                [orderId](const Order& o) { return o.id == orderId; }), buyOrders.end());
            buyOrders.push_back(newOrder);
            return matchOrders();
        }
    }
    for (auto& order : sellOrders) {
        if (order.id == orderId) {
            if (newPrice == order.price && newQuantity <= order.quantity) {
                order.quantity = newQuantity;
                return matchOrders();
            }
            Order newOrder = order;
            newOrder.price = newPrice;
            newOrder.quantity = newQuantity;
            newOrder.sequence = nextSequence++;
            sellOrders.erase(std::remove_if(sellOrders.begin(), sellOrders.end(),
                [orderId](const Order& o) { return o.id == orderId; }), sellOrders.end());
            sellOrders.push_back(newOrder);
            return matchOrders();
        }
    }
    throw std::invalid_argument("Order not found.");
}