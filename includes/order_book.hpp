#include <vector>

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

class OrderBook {
public:
    OrderBook() = default;

    std::vector<Trade> matchOrders();
    AddResult addOrder(const Order& order);
    void cancelOrder(int orderId);
    std::vector<Trade> amendOrder(int orderId, double newPrice, int newQuantity);
private:
    std::vector<Order> buyOrders;
    std::vector<Order> sellOrders;
    int nextOrderId = 1;
    int nextSequence = 1;
};