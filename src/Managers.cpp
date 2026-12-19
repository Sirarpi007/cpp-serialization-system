#include "../include/Managers.h"

#include <iostream>
#include <iomanip>
#include <stdexcept>

namespace Shop
{

    void Inventory::addProduct(std::unique_ptr<Product> product)
    {
        if (!product)
        {
            throw std::invalid_argument("Product cannot be empty!");
        }

        if (productExists(product->getId()))
        {
            throw std::invalid_argument("Product ID already exists!");
        }

        products.push_back(std::move(product));
    }

    Product *Inventory::findProduct(int id)
    {
        for (auto &product : products)
        {
            if (product->getId() == id)
            {
                return product.get();
            }
        }

        return nullptr;
    }

    const Product *Inventory::findProduct(int id) const
    {
        for (const auto &product : products)
        {
            if (product->getId() == id)
            {
                return product.get();
            }
        }

        return nullptr;
    }

    bool Inventory::removeProduct(int id)
    {
        for (auto it = products.begin(); it != products.end(); ++it)
        {
            if ((*it)->getId() == id)
            {
                products.erase(it);
                return true;
            }
        }

        return false;
    }

    void Inventory::displayProducts() const
    {
        if (products.empty())
        {
            std::cout << "\nNo products available.\n";
            return;
        }

        std::cout << "\n========== PRODUCT INVENTORY ==========\n";

        for (const auto &product : products)
        {
            product->display();
            std::cout << "---------------------------------------\n";
        }
    }

    const std::vector<std::unique_ptr<Product>> &
    Inventory::getProducts() const
    {
        return products;
    }

    size_t Inventory::getProductCount() const
    {
        return products.size();
    }

    int Inventory::getTotalQuantity() const
    {
        int total = 0;

        for (const auto &product : products)
        {
            total += product->getQuantity();
        }

        return total;
    }

    double Inventory::getTotalValue() const
    {
        double total = 0;

        for (const auto &product : products)
        {
            total += product->getPrice() * product->getQuantity();
        }

        return total;
    }

    bool Inventory::productExists(int id) const
    {
        for (const auto &product : products)
        {
            if (product->getId() == id)
            {
                return true;
            }
        }

        return false;
    }

    void Inventory::clear()
    {
        products.clear();
    }

    void CustomerManager::addCustomer(const Customer &customer)
    {
        if (customers.exists(customer.getId()))
        {
            throw std::invalid_argument("Customer ID already exists!");
        }

        customers.add(customer);
    }

    Customer *CustomerManager::findCustomer(int id)
    {
        return customers.findById(id);
    }

    bool CustomerManager::removeCustomer(int id)
    {
        return customers.removeById(id);
    }

    void CustomerManager::displayCustomers() const
    {
        if (customers.size() == 0)
        {
            std::cout << "\nNo customers registered.\n";
            return;
        }

        std::cout << "\n========== CUSTOMERS ==========\n";

        for (const auto &customer : customers.getAll())
        {
            customer.display();
            std::cout << "-------------------------------\n";
        }
    }

    const std::vector<Customer> &CustomerManager::getCustomers() const
    {
        return customers.getAll();
    }

    bool CustomerManager::customerExists(int id) const
    {
        return customers.exists(id);
    }

    size_t CustomerManager::getCustomerCount() const
    {
        return customers.size();
    }

    void CustomerManager::clear()
    {
        customers.clear();
    }

    void OrderManager::addOrder(const Order &order)
    {
        if (orders.exists(order.getId()))
        {
            throw std::invalid_argument("Order ID already exists!");
        }

        orders.add(order);
    }

    Order *OrderManager::findOrder(int id)
    {
        return orders.findById(id);
    }

    bool OrderManager::removeOrder(int id)
    {
        return orders.removeById(id);
    }

    void OrderManager::displayOrders() const
    {
        if (orders.size() == 0)
        {
            std::cout << "\nNo orders available.\n";
            return;
        }

        std::cout << "\n========== ORDERS ==========\n";

        for (const auto &order : orders.getAll())
        {
            order.display();
            std::cout << "----------------------------\n";
        }
    }

    const std::vector<Order> &OrderManager::getOrders() const
    {
        return orders.getAll();
    }

    bool OrderManager::orderExists(int id) const
    {
        return orders.exists(id);
    }

    size_t OrderManager::getOrderCount() const
    {
        return orders.size();
    }

    double OrderManager::getTotalSales() const
    {
        double total = 0;

        for (const auto &order : orders.getAll())
        {
            if (order.getStatus() == "Completed")
            {
                total += order.calculateTotal();
            }
        }

        return total;
    }

    void OrderManager::clear()
    {
        orders.clear();
    }

}