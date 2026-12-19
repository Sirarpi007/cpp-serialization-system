
#pragma once

#include "Models.h"

#include <vector>
#include <memory>
#include <string>

namespace Shop
{

    template <typename T>
    class Repository
    {
    private:
        std::vector<T> records;

    public:
        void add(const T &item)
        {
            records.push_back(item);
        }

        T *findById(int id)
        {
            for (auto &item : records)
            {
                if (item.getId() == id)
                {
                    return &item;
                }
            }

            return nullptr;
        }

        bool removeById(int id)
        {
            for (auto it = records.begin(); it != records.end(); ++it)
            {
                if (it->getId() == id)
                {
                    records.erase(it);
                    return true;
                }
            }

            return false;
        }

        const std::vector<T> &getAll() const
        {
            return records;
        }

        std::vector<T> &getAll()
        {
            return records;
        }

        bool exists(int id) const
        {
            for (const auto &item : records)
            {
                if (item.getId() == id)
                {
                    return true;
                }
            }

            return false;
        }

        size_t size() const
        {
            return records.size();
        }

        void clear()
        {
            records.clear();
        }
    };

    class Inventory
    {
    private:
        std::vector<std::unique_ptr<Product>> products;

    public:
        void addProduct(std::unique_ptr<Product> product);

        Product *findProduct(int id);
        const Product *findProduct(int id) const;

        bool removeProduct(int id);

        void displayProducts() const;

        const std::vector<std::unique_ptr<Product>> &getProducts() const;

        size_t getProductCount() const;

        int getTotalQuantity() const;

        double getTotalValue() const;

        bool productExists(int id) const;

        void clear();
    };

    class CustomerManager
    {
    private:
        Repository<Customer> customers;

    public:
        void addCustomer(const Customer &customer);

        Customer *findCustomer(int id);

        bool removeCustomer(int id);

        void displayCustomers() const;

        const std::vector<Customer> &getCustomers() const;

        bool customerExists(int id) const;

        size_t getCustomerCount() const;

        void clear();
    };

    class OrderManager
    {
    private:
        Repository<Order> orders;

    public:
        void addOrder(const Order &order);

        Order *findOrder(int id);

        bool removeOrder(int id);

        void displayOrders() const;

        const std::vector<Order> &getOrders() const;

        bool orderExists(int id) const;

        size_t getOrderCount() const;

        double getTotalSales() const;

        void clear();
    };

}
