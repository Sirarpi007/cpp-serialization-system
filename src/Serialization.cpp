#include "../include/Serialization.h"

#include <fstream>
#include <iomanip>
#include <cstdint>
#include <stdexcept>
#include <unordered_set>

namespace Shop
{

    namespace
    {

        const std::string TEXT_SIGNATURE = "INVENTORY_SERIALIZATION";
        const char BINARY_SIGNATURE[8] = {'I', 'N', 'V', 'S', 'Y', 'S', '1', '\0'};

        const uint32_t MAX_RECORDS = 100000;
        const uint32_t MAX_STRING_LENGTH = 1000000;

        void writeString(std::ofstream &file, const std::string &value)
        {
            uint32_t length = static_cast<uint32_t>(value.size());

            file.write(reinterpret_cast<const char *>(&length), sizeof(length));
            file.write(value.data(), length);

            if (!file)
            {
                throw std::runtime_error("Failed to write string!");
            }
        }

        std::string readString(std::ifstream &file)
        {
            uint32_t length = 0;

            file.read(reinterpret_cast<char *>(&length), sizeof(length));

            if (!file || length > MAX_STRING_LENGTH)
            {
                throw std::runtime_error("Invalid string length!");
            }

            std::string value(length, '\0');

            file.read(&value[0], length);

            if (!file)
            {
                throw std::runtime_error("Failed to read string!");
            }

            return value;
        }

        template <typename T>
        void writeValue(std::ofstream &file, const T &value)
        {
            file.write(reinterpret_cast<const char *>(&value), sizeof(T));

            if (!file)
            {
                throw std::runtime_error("Binary write error!");
            }
        }

        template <typename T>
        T readValue(std::ifstream &file)
        {
            T value{};

            file.read(reinterpret_cast<char *>(&value), sizeof(T));

            if (!file)
            {
                throw std::runtime_error("Binary read error!");
            }

            return value;
        }

        void writeProduct(std::ofstream &file, const Product &product)
        {
            writeValue(file, product.getId());
            writeString(file, product.getName());
            writeValue(file, product.getPrice());
            writeValue(file, product.getQuantity());

            writeString(file, product.getType());

            if (product.getType() == "Physical")
            {
                const auto &physical =
                    dynamic_cast<const PhysicalProduct &>(product);

                writeValue(file, physical.getWeight());
            }
            else if (product.getType() == "Digital")
            {
                const auto &digital =
                    dynamic_cast<const DigitalProduct &>(product);

                writeValue(file, digital.getFileSize());
            }
            else
            {
                throw std::runtime_error("Unknown product type!");
            }
        }

        std::unique_ptr<Product> readProduct(std::ifstream &file)
        {
            int id = readValue<int>(file);
            std::string name = readString(file);
            double price = readValue<double>(file);
            int quantity = readValue<int>(file);

            std::string type = readString(file);

            if (type == "Physical")
            {
                double weight = readValue<double>(file);

                return std::make_unique<PhysicalProduct>(
                    id, name, price, quantity, weight);
            }

            if (type == "Digital")
            {
                double fileSize = readValue<double>(file);

                return std::make_unique<DigitalProduct>(
                    id, name, price, quantity, fileSize);
            }

            throw std::runtime_error("Unknown product type!");
        }

    }

    void SerializationManager::validateData(
        const Inventory &inventory,
        const CustomerManager &customers,
        const OrderManager &orders)
    {
        std::unordered_set<int> productIds;
        std::unordered_set<int> customerIds;
        std::unordered_set<int> orderIds;

        for (const auto &product : inventory.getProducts())
        {
            if (!product || !productIds.insert(product->getId()).second)
            {
                throw std::runtime_error("Invalid or duplicate product!");
            }
        }

        for (const auto &customer : customers.getCustomers())
        {
            if (!customerIds.insert(customer.getId()).second)
            {
                throw std::runtime_error("Duplicate customer!");
            }
        }

        for (const auto &order : orders.getOrders())
        {
            if (!orderIds.insert(order.getId()).second)
            {
                throw std::runtime_error("Duplicate order!");
            }

            if (!customerIds.count(order.getCustomerId()))
            {
                throw std::runtime_error("Order customer does not exist!");
            }

            for (const auto &item : order.getItems())
            {
                if (!productIds.count(item.getProductId()))
                {
                    throw std::runtime_error("Order product does not exist!");
                }
            }
        }
    }

    bool SerializationManager::saveToText(
        const std::string &filename,
        const Inventory &inventory,
        const CustomerManager &customers,
        const OrderManager &orders)
    {
        try
        {
            validateData(inventory, customers, orders);

            std::ofstream file(filename);

            if (!file)
            {
                return false;
            }

            file << TEXT_SIGNATURE << '\n';
            file << FORMAT_VERSION << '\n';

            file << inventory.getProductCount() << '\n';

            for (const auto &product : inventory.getProducts())
            {
                file << product->getType() << ' '
                     << product->getId() << ' '
                     << std::quoted(product->getName()) << ' '
                     << std::setprecision(17) << product->getPrice() << ' '
                     << product->getQuantity();

                if (product->getType() == "Physical")
                {
                    const auto *physical =
                        dynamic_cast<const PhysicalProduct *>(product.get());

                    file << ' ' << physical->getWeight();
                }
                else
                {
                    const auto *digital =
                        dynamic_cast<const DigitalProduct *>(product.get());

                    file << ' ' << digital->getFileSize();
                }

                file << '\n';
            }

            file << customers.getCustomerCount() << '\n';

            for (const auto &customer : customers.getCustomers())
            {
                file << customer.getId() << ' '
                     << std::quoted(customer.getName()) << ' '
                     << std::quoted(customer.getEmail()) << ' '
                     << std::quoted(customer.getPhone()) << '\n';
            }

            file << orders.getOrderCount() << '\n';

            for (const auto &order : orders.getOrders())
            {
                file << order.getId() << ' '
                     << order.getCustomerId() << ' '
                     << std::quoted(order.getStatus()) << ' '
                     << order.getItems().size() << '\n';

                for (const auto &item : order.getItems())
                {
                    file << item.getProductId() << ' '
                         << item.getQuantity() << ' '
                         << std::setprecision(17)
                         << item.getUnitPrice() << '\n';
                }
            }

            file.flush();

            return static_cast<bool>(file);
        }
        catch (...)
        {
            return false;
        }
    }

    bool SerializationManager::loadFromText(
        const std::string &filename,
        Inventory &inventory,
        CustomerManager &customers,
        OrderManager &orders)
    {
        try
        {
            std::ifstream file(filename);

            if (!file)
            {
                return false;
            }

            std::string signature;
            int version = 0;

            std::getline(file, signature);
            file >> version;

            if (signature != TEXT_SIGNATURE || version != FORMAT_VERSION)
            {
                return false;
            }

            Inventory newInventory;
            CustomerManager newCustomers;
            OrderManager newOrders;

            uint32_t productCount = 0;
            file >> productCount;

            if (!file || productCount > MAX_RECORDS)
            {
                return false;
            }

            for (uint32_t i = 0; i < productCount; ++i)
            {
                std::string type;
                int id, quantity;
                double price, extra;
                std::string name;

                file >> type >> id >> std::quoted(name) >> price >> quantity >> extra;

                if (!file)
                {
                    return false;
                }

                if (type == "Physical")
                {
                    newInventory.addProduct(
                        std::make_unique<PhysicalProduct>(
                            id, name, price, quantity, extra));
                }
                else if (type == "Digital")
                {
                    newInventory.addProduct(
                        std::make_unique<DigitalProduct>(
                            id, name, price, quantity, extra));
                }
                else
                {
                    return false;
                }
            }

            uint32_t customerCount = 0;
            file >> customerCount;

            if (!file || customerCount > MAX_RECORDS)
            {
                return false;
            }

            for (uint32_t i = 0; i < customerCount; ++i)
            {
                int id;
                std::string name, email, phone;

                file >> id >> std::quoted(name) >> std::quoted(email) >> std::quoted(phone);

                if (!file)
                {
                    return false;
                }

                newCustomers.addCustomer(
                    Customer(id, name, email, phone));
            }

            uint32_t orderCount = 0;
            file >> orderCount;

            if (!file || orderCount > MAX_RECORDS)
            {
                return false;
            }

            for (uint32_t i = 0; i < orderCount; ++i)
            {
                int id, customerId;
                std::string status;
                uint32_t itemCount = 0;

                file >> id >> customerId >> std::quoted(status) >> itemCount;

                if (!file || itemCount > MAX_RECORDS)
                {
                    return false;
                }

                Order order(id, customerId);
                order.setStatus(status);

                for (uint32_t j = 0; j < itemCount; ++j)
                {
                    int productId, quantity;
                    double unitPrice;

                    file >> productId >> quantity >> unitPrice;

                    if (!file)
                    {
                        return false;
                    }

                    order.addItem(
                        OrderItem(productId, quantity, unitPrice));
                }

                newOrders.addOrder(order);
            }

            validateData(newInventory, newCustomers, newOrders);

            inventory = std::move(newInventory);
            customers = std::move(newCustomers);
            orders = std::move(newOrders);

            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    bool SerializationManager::saveToBinary(
        const std::string &filename,
        const Inventory &inventory,
        const CustomerManager &customers,
        const OrderManager &orders)
    {
        try
        {
            validateData(inventory, customers, orders);

            std::ofstream file(filename, std::ios::binary);

            if (!file)
            {
                return false;
            }

            file.write(BINARY_SIGNATURE, sizeof(BINARY_SIGNATURE));

            writeValue(file, FORMAT_VERSION);

            uint32_t productCount =
                static_cast<uint32_t>(inventory.getProductCount());

            writeValue(file, productCount);

            for (const auto &product : inventory.getProducts())
            {
                writeProduct(file, *product);
            }

            uint32_t customerCount =
                static_cast<uint32_t>(customers.getCustomerCount());

            writeValue(file, customerCount);

            for (const auto &customer : customers.getCustomers())
            {
                writeValue(file, customer.getId());
                writeString(file, customer.getName());
                writeString(file, customer.getEmail());
                writeString(file, customer.getPhone());
            }

            uint32_t orderCount =
                static_cast<uint32_t>(orders.getOrderCount());

            writeValue(file, orderCount);

            for (const auto &order : orders.getOrders())
            {
                writeValue(file, order.getId());
                writeValue(file, order.getCustomerId());
                writeString(file, order.getStatus());

                uint32_t itemCount =
                    static_cast<uint32_t>(order.getItems().size());

                writeValue(file, itemCount);

                for (const auto &item : order.getItems())
                {
                    writeValue(file, item.getProductId());
                    writeValue(file, item.getQuantity());
                    writeValue(file, item.getUnitPrice());
                }
            }

            file.flush();

            return static_cast<bool>(file);
        }
        catch (...)
        {
            return false;
        }
    }

    bool SerializationManager::loadFromBinary(
        const std::string &filename,
        Inventory &inventory,
        CustomerManager &customers,
        OrderManager &orders)
    {
        try
        {
            std::ifstream file(filename, std::ios::binary);

            if (!file)
            {
                return false;
            }

            char signature[8]{};

            file.read(signature, sizeof(signature));

            if (!file || std::string(signature, 7) != "INVSYS1")
            {
                return false;
            }

            int version = readValue<int>(file);

            if (version != FORMAT_VERSION)
            {
                return false;
            }

            Inventory newInventory;
            CustomerManager newCustomers;
            OrderManager newOrders;

            uint32_t productCount = readValue<uint32_t>(file);

            if (productCount > MAX_RECORDS)
            {
                return false;
            }

            for (uint32_t i = 0; i < productCount; ++i)
            {
                newInventory.addProduct(readProduct(file));
            }

            uint32_t customerCount = readValue<uint32_t>(file);

            if (customerCount > MAX_RECORDS)
            {
                return false;
            }

            for (uint32_t i = 0; i < customerCount; ++i)
            {
                int id = readValue<int>(file);

                std::string name = readString(file);
                std::string email = readString(file);
                std::string phone = readString(file);

                newCustomers.addCustomer(
                    Customer(id, name, email, phone));
            }

            uint32_t orderCount = readValue<uint32_t>(file);

            if (orderCount > MAX_RECORDS)
            {
                return false;
            }

            for (uint32_t i = 0; i < orderCount; ++i)
            {
                int id = readValue<int>(file);
                int customerId = readValue<int>(file);

                std::string status = readString(file);

                uint32_t itemCount = readValue<uint32_t>(file);

                if (itemCount > MAX_RECORDS)
                {
                    return false;
                }

                Order order(id, customerId);
                order.setStatus(status);

                for (uint32_t j = 0; j < itemCount; ++j)
                {
                    int productId = readValue<int>(file);
                    int quantity = readValue<int>(file);
                    double unitPrice = readValue<double>(file);

                    order.addItem(
                        OrderItem(productId, quantity, unitPrice));
                }

                newOrders.addOrder(order);
            }

            validateData(newInventory, newCustomers, newOrders);

            inventory = std::move(newInventory);
            customers = std::move(newCustomers);
            orders = std::move(newOrders);

            return true;
        }
        catch (...)
        {
            return false;
        }
    }

}