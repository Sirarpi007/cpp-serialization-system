#include "../include/Models.h"
#include <stdexcept>
#include <iomanip>

namespace Shop
{

    Product::Product(int id, const std::string &name,
                     double price, int quantity)
        : id(id), name(name), price(price), quantity(quantity)
    {
        if (id <= 0 || name.empty() || price < 0 || quantity < 0)
        {
            throw std::invalid_argument("Invalid product data!");
        }
    }

    Product::~Product() = default;

    int Product::getId() const
    {
        return id;
    }

    std::string Product::getName() const
    {
        return name;
    }

    double Product::getPrice() const
    {
        return price;
    }

    int Product::getQuantity() const
    {
        return quantity;
    }

    void Product::setName(const std::string &name)
    {
        if (name.empty())
        {
            throw std::invalid_argument("Product name cannot be empty!");
        }
        this->name = name;
    }

    void Product::setPrice(double price)
    {
        if (price < 0)
        {
            throw std::invalid_argument("Price cannot be negative!");
        }
        this->price = price;
    }

    void Product::setQuantity(int quantity)
    {
        if (quantity < 0)
        {
            throw std::invalid_argument("Quantity cannot be negative!");
        }
        this->quantity = quantity;
    }

    void Product::display() const
    {
        std::cout << "ID: " << id
                  << "\nName: " << name
                  << "\nPrice: " << price
                  << "\nQuantity: " << quantity << '\n';
    }

    PhysicalProduct::PhysicalProduct(
        int id, const std::string &name,
        double price, int quantity, double weight)
        : Product(id, name, price, quantity), weight(weight)
    {
        if (weight <= 0)
        {
            throw std::invalid_argument("Invalid product weight!");
        }
    }

    double PhysicalProduct::getWeight() const
    {
        return weight;
    }

    std::string PhysicalProduct::getType() const
    {
        return "Physical";
    }

    void PhysicalProduct::display() const
    {
        Product::display();
        std::cout << "Type: Physical\n"
                  << "Weight: " << weight << " kg\n";
    }

    DigitalProduct::DigitalProduct(
        int id, const std::string &name,
        double price, int quantity, double fileSize)
        : Product(id, name, price, quantity), fileSize(fileSize)
    {
        if (fileSize <= 0)
        {
            throw std::invalid_argument("Invalid file size!");
        }
    }

    double DigitalProduct::getFileSize() const
    {
        return fileSize;
    }

    std::string DigitalProduct::getType() const
    {
        return "Digital";
    }

    void DigitalProduct::display() const
    {
        Product::display();
        std::cout << "Type: Digital\n"
                  << "File size: " << fileSize << " MB\n";
    }

    Customer::Customer(int id, const std::string &name,
                       const std::string &email,
                       const std::string &phone)
        : id(id), name(name), email(email), phone(phone)
    {
        if (id <= 0 || name.empty() || email.empty())
        {
            throw std::invalid_argument("Invalid customer data!");
        }
    }

    int Customer::getId() const
    {
        return id;
    }

    std::string Customer::getName() const
    {
        return name;
    }

    std::string Customer::getEmail() const
    {
        return email;
    }

    std::string Customer::getPhone() const
    {
        return phone;
    }

    void Customer::display() const
    {
        std::cout << "Customer ID: " << id
                  << "\nName: " << name
                  << "\nEmail: " << email
                  << "\nPhone: " << phone << '\n';
    }

    OrderItem::OrderItem(int productId, int quantity, double unitPrice)
        : productId(productId), quantity(quantity), unitPrice(unitPrice)
    {
        if (productId <= 0 || quantity <= 0 || unitPrice < 0)
        {
            throw std::invalid_argument("Invalid order item!");
        }
    }

    int OrderItem::getProductId() const
    {
        return productId;
    }

    int OrderItem::getQuantity() const
    {
        return quantity;
    }

    double OrderItem::getUnitPrice() const
    {
        return unitPrice;
    }

    double OrderItem::getTotal() const
    {
        return quantity * unitPrice;
    }

    Order::Order(int id, int customerId)
        : id(id), customerId(customerId), status("Pending")
    {
        if (id <= 0 || customerId <= 0)
        {
            throw std::invalid_argument("Invalid order data!");
        }
    }

    int Order::getId() const
    {
        return id;
    }

    int Order::getCustomerId() const
    {
        return customerId;
    }

    std::string Order::getStatus() const
    {
        return status;
    }

    const std::vector<OrderItem> &Order::getItems() const
    {
        return items;
    }

    void Order::addItem(const OrderItem &item)
    {
        items.push_back(item);
    }

    void Order::setStatus(const std::string &status)
    {
        if (status != "Pending" &&
            status != "Processing" &&
            status != "Completed" &&
            status != "Cancelled")
        {
            throw std::invalid_argument("Unknown order status!");
        }

        this->status = status;
    }

    double Order::calculateTotal() const
    {
        double total = 0;

        for (const auto &item : items)
        {
            total += item.getTotal();
        }

        return total;
    }

    void Order::display() const
    {
        std::cout << "\nOrder ID: " << id
                  << "\nCustomer ID: " << customerId
                  << "\nStatus: " << status
                  << "\nItems: " << items.size()
                  << "\nTotal: " << std::fixed
                  << std::setprecision(2)
                  << calculateTotal() << '\n';
    }

}