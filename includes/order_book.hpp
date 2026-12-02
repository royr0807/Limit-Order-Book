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
};

struct Trade {
    double price;
    int quantity;
};

class OrderBook {
public:
    ~OrderBook() = default;
    OrderBook(const OrderBook& rhs) = default;
    OrderBook& operator=(const OrderBook& rhs) = default;

    std::vector<Trade> matchOrders();
    void addOrder(const Order& order);
    void cancelOrder(int orderId);
    void amendOrder(int orderId, double newPrice, int newQuantity);
private:
    std::vector<Order> buyOrders;
    std::vector<Order> sellOrders;
    int nextOrderId = 1;
};