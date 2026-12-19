#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <memory>

namespace Shop
{

    class Product
    {
    private:
        int id;
        std::string name;
        double price;
        int quantity;

    public:
        Product(int id, const std::string &name,
                double price, int quantity);

        virtual ~Product();

        int getId() const;
        std::string getName() const;
        double getPrice() const;
        int getQuantity() const;

        void setName(const std::string &name);
        void setPrice(double price);
        void setQuantity(int quantity);

        virtual std::string getType() const = 0;
        virtual void display() const;
    };

    class PhysicalProduct : public Product
    {
    private:
        double weight;

    public:
        PhysicalProduct(int id, const std::string &name,
                        double price, int quantity,
                        double weight);

        double getWeight() const;
        std::string getType() const override;
        void display() const override;
    };

    class DigitalProduct : public Product
    {
    private:
        double fileSize;

    public:
        DigitalProduct(int id, const std::string &name,
                       double price, int quantity,
                       double fileSize);

        double getFileSize() const;
        std::string getType() const override;
        void display() const override;
    };

    class Customer
    {
    private:
        int id;
        std::string name;
        std::string email;
        std::string phone;

    public:
        Customer(int id, const std::string &name,
                 const std::string &email,
                 const std::string &phone);

        int getId() const;
        std::string getName() const;
        std::string getEmail() const;
        std::string getPhone() const;

        void display() const;
    };

    class OrderItem
    {
    private:
        int productId;
        int quantity;
        double unitPrice;

    public:
        OrderItem(int productId, int quantity, double unitPrice);

        int getProductId() const;
        int getQuantity() const;
        double getUnitPrice() const;

        double getTotal() const;
    };

    class Order
    {
    private:
        int id;
        int customerId;
        std::vector<OrderItem> items;
        std::string status;

    public:
        Order(int id, int customerId);

        int getId() const;
        int getCustomerId() const;
        std::string getStatus() const;

        const std::vector<OrderItem> &getItems() const;

        void addItem(const OrderItem &item);
        void setStatus(const std::string &status);

        double calculateTotal() const;
        void display() const;
    };

}