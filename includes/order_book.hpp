#include <vector>

enum class OrderType {
    BUY,
    SELL
};

struct Order {
    OrderType type;
    double price;
    int quantity;
};

struct Trade {
    double price;
    int quantity;
};

class OrderBook {
public:
    void addOrder(const Order& order);
    std::vector<Trade> matchOrders();
    void addOrder(const Order& order);
    bool cancelOrder(int orderId);
    bool editOrder(int orderId, double newPrice, int newQuantity);
private:
    std::vector<Order> buyOrders;
    std::vector<Order> sellOrders;
};