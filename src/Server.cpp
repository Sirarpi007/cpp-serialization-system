#include "../include/Server.h"
#include "../include/Serialization.h"

#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <string>
#include <map>
#include <iomanip>
#include <cctype>

#pragma comment(lib, "ws2_32.lib")

namespace
{

    std::string urlDecode(const std::string &value)
    {
        std::string result;
        result.reserve(value.size());

        for (size_t i = 0; i < value.size(); ++i)
        {
            if (value[i] == '+')
            {
                result += ' ';
            }
            else if (value[i] == '%' && i + 2 < value.size())
            {
                std::string hex = value.substr(i + 1, 2);
                char ch = static_cast<char>(std::strtol(hex.c_str(), nullptr, 16));
                result += ch;
                i += 2;
            }
            else
            {
                result += value[i];
            }
        }

        return result;
    }

    std::string urlEncode(const std::string &value)
    {
        std::ostringstream out;
        out << std::hex << std::uppercase;

        for (unsigned char c : value)
        {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
            {
                out << c;
            }
            else if (c == ' ')
            {
                out << '+';
            }
            else
            {
                out << '%' << std::setw(2) << std::setfill('0') << static_cast<int>(c);
            }
        }

        return out.str();
    }

    std::map<std::string, std::string> parsePhpForm(const std::string &body)
    {
        std::map<std::string, std::string> fields;
        size_t start = 0;

        while (start < body.size())
        {
            size_t amp = body.find('&', start);
            std::string pair = (amp == std::string::npos)
                                   ? body.substr(start)
                                   : body.substr(start, amp - start);

            size_t eq = pair.find('=');
            if (eq != std::string::npos)
            {
                std::string key = urlDecode(pair.substr(0, eq));
                std::string val = urlDecode(pair.substr(eq + 1));
                fields[key] = val;
            }

            if (amp == std::string::npos)
                break;
            start = amp + 1;
        }

        return fields;
    }

    bool getFormString(
        const std::map<std::string, std::string> &fields,
        const std::string &key,
        std::string &value)
    {
        auto it = fields.find(key);
        if (it == fields.end())
            return false;
        value = it->second;
        return true;
    }

    bool getFormNumber(
        const std::map<std::string, std::string> &fields,
        const std::string &key,
        double &value)
    {
        auto it = fields.find(key);
        if (it == fields.end())
            return false;
        try
        {
            value = std::stod(it->second);
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    void sendResponse(SOCKET clientSocket,
                      const std::string &content,
                      const std::string &contentType = "text/plain; charset=utf-8")
    {
        std::string response =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: " +
            contentType + "\r\n" +
            "Access-Control-Allow-Origin: http://localhost:8080\r\n"
            "Content-Length: " +
            std::to_string(content.size()) + "\r\n"
                                             "Connection: close\r\n\r\n" +
            content;

        size_t totalSent = 0;

        while (totalSent < response.size())
        {
            int sent = send(
                clientSocket,
                response.data() + totalSent,
                static_cast<int>(response.size() - totalSent),
                0);

            if (sent <= 0)
            {
                break;
            }

            totalSent += sent;
        }
    }

}

namespace Shop
{

    namespace fs = std::filesystem;

    HttpServer::HttpServer(
        Inventory &inventory,
        CustomerManager &customerManager,
        OrderManager &orderManager)
        : inventory(inventory),
          customerManager(customerManager),
          orderManager(orderManager),
          running(false)
    {
    }

    void HttpServer::start(int port)
    {
        WSADATA wsaData;

        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
        {
            std::cerr << "Winsock initialization failed!\n";
            return;
        }

        SOCKET serverSocket = socket(
            AF_INET,
            SOCK_STREAM,
            IPPROTO_TCP);

        if (serverSocket == INVALID_SOCKET)
        {
            std::cerr << "Socket creation failed!\n";
            WSACleanup();
            return;
        }

        sockaddr_in serverAddress{};

        serverAddress.sin_family = AF_INET;
        serverAddress.sin_port = htons(port);
        serverAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

        if (bind(
                serverSocket,
                reinterpret_cast<sockaddr *>(&serverAddress),
                sizeof(serverAddress)) == SOCKET_ERROR)
        {
            std::cerr << "Binding failed!\n";
            closesocket(serverSocket);
            WSACleanup();
            return;
        }

        if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR)
        {
            std::cerr << "Listening failed!\n";
            closesocket(serverSocket);
            WSACleanup();
            return;
        }

        running = true;

        std::cout << "\n=================================\n";
        std::cout << "Inventory System Server Started\n";
        std::cout << "Address: http://localhost:" << port << '\n';
        std::cout << "=================================\n";

        while (running)
        {
            SOCKET clientSocket = accept(
                serverSocket,
                nullptr,
                nullptr);

            if (clientSocket == INVALID_SOCKET)
            {
                continue;
            }

            handleClient(
                static_cast<std::uintptr_t>(clientSocket));

            closesocket(clientSocket);
        }

        closesocket(serverSocket);
        WSACleanup();
    }

    void HttpServer::handleClient(std::uintptr_t clientSocketValue)
    {
        SOCKET clientSocket = static_cast<SOCKET>(clientSocketValue);

        std::string request;
        char buffer[4096];

        size_t headerEnd = std::string::npos;
        size_t contentLength = 0;

        while (headerEnd == std::string::npos)
        {
            int received = recv(clientSocket, buffer, sizeof(buffer), 0);

            if (received <= 0)
                return;

            request.append(buffer, received);

            headerEnd = request.find("\r\n\r\n");

            if (request.size() > 65536)
                return;
        }

        std::string headers = request.substr(0, headerEnd + 2);

        size_t lengthPosition = headers.find("Content-Length:");

        if (lengthPosition != std::string::npos)
        {
            lengthPosition += 15;

            while (lengthPosition < headers.size() &&
                   headers[lengthPosition] == ' ')
            {
                lengthPosition++;
            }

            try
            {
                contentLength = std::stoul(headers.substr(lengthPosition));
            }
            catch (...)
            {
                return;
            }
        }

        size_t bodyStart = headerEnd + 4;

        while (request.size() - bodyStart < contentLength)
        {
            int received = recv(clientSocket, buffer, sizeof(buffer), 0);

            if (received <= 0)
                return;

            request.append(buffer, received);
        }

        std::istringstream requestStream(request);

        std::string method;
        std::string path;
        std::string protocol;

        requestStream >> method >> path >> protocol;

        if (method != "GET" &&
            method != "POST" &&
            method != "DELETE" &&
            method != "PUT")
        {
            std::string response =
                "HTTP/1.1 405 Method Not Allowed\r\n"
                "Content-Length: 0\r\n"
                "Connection: close\r\n\r\n";

            send(
                clientSocket,
                response.c_str(),
                static_cast<int>(response.size()),
                0);

            return;
        }

        if (method == "GET" && path == "/api/stats")
        {
            std::ostringstream payload;
            payload << "products=" << inventory.getProductCount()
                    << "&customers=" << customerManager.getCustomerCount()
                    << "&orders=" << orderManager.getOrderCount()
                    << "&value=" << std::fixed << std::setprecision(2) << inventory.getTotalValue();

            sendResponse(clientSocket, payload.str());
            return;
        }

        if (method == "PUT" && path.find("/api/products/") == 0)
        {
            std::string idText = path.substr(std::string("/api/products/").size());

            try
            {
                int id = std::stoi(idText);

                if (id <= 0)
                {
                    sendResponse(clientSocket, "status=error&error=Invalid+product+ID");
                    return;
                }

                Product *product = inventory.findProduct(id);

                if (product == nullptr)
                {
                    sendResponse(clientSocket, "status=error&error=Product+not+found");
                    return;
                }

                std::string body = request.substr(bodyStart, contentLength);
                auto fields = parsePhpForm(body);

                std::string name;
                double price;
                double quantityValue;

                if (!getFormString(fields, "name", name) ||
                    !getFormNumber(fields, "price", price) ||
                    !getFormNumber(fields, "quantity", quantityValue))
                {
                    sendResponse(clientSocket, "status=error&error=Invalid+product+data");
                    return;
                }

                if (name.empty() ||
                    price <= 0 ||
                    quantityValue < 0 ||
                    quantityValue > 2147483647 ||
                    quantityValue != static_cast<int>(quantityValue))
                {
                    sendResponse(clientSocket, "status=error&error=Invalid+product+values");
                    return;
                }

                product->setName(name);
                product->setPrice(price);
                product->setQuantity(static_cast<int>(quantityValue));

                sendResponse(clientSocket, "status=ok&success=1");
            }
            catch (const std::exception &)
            {
                sendResponse(clientSocket, "status=error&error=Update+failed");
            }

            return;
        }

        if (method == "DELETE" && path.find("/api/products/") == 0)
        {
            std::string idText = path.substr(std::string("/api/products/").size());

            try
            {
                int id = std::stoi(idText);

                if (id <= 0)
                {
                    sendResponse(clientSocket, "status=error&error=Invalid+product+ID");
                    return;
                }

                if (!inventory.productExists(id))
                {
                    sendResponse(clientSocket, "status=error&error=Product+not+found");
                    return;
                }

                inventory.removeProduct(id);

                sendResponse(clientSocket, "status=ok&success=1");
            }
            catch (...)
            {
                sendResponse(clientSocket, "status=error&error=Invalid+product+ID");
            }

            return;
        }

        if (method == "POST" && path == "/api/products")
        {
            std::string body = request.substr(bodyStart, contentLength);
            auto fields = parsePhpForm(body);

            std::string name;
            std::string type;

            double idValue, price, quantityValue;
            double extraValue;

            if (!getFormString(fields, "name", name) ||
                !getFormString(fields, "type", type) ||
                !getFormNumber(fields, "id", idValue) ||
                !getFormNumber(fields, "price", price) ||
                !getFormNumber(fields, "quantity", quantityValue))
            {
                sendResponse(clientSocket, "status=error&error=Invalid+product+data");
                return;
            }

            if (idValue < 1 || idValue > 2147483647 ||
                idValue != static_cast<int>(idValue) ||
                quantityValue < 0 ||
                quantityValue > 2147483647 ||
                quantityValue != static_cast<int>(quantityValue) ||
                price <= 0 ||
                name.empty())
            {
                sendResponse(clientSocket, "status=error&error=Invalid+product+values");
                return;
            }

            int id = static_cast<int>(idValue);
            int quantity = static_cast<int>(quantityValue);

            try
            {
                if (type == "Physical")
                {
                    if (!getFormNumber(fields, "weight", extraValue) ||
                        extraValue <= 0)
                    {
                        sendResponse(clientSocket, "status=error&error=Invalid+weight");
                        return;
                    }

                    inventory.addProduct(
                        std::make_unique<PhysicalProduct>(
                            id, name, price, quantity, extraValue));
                }
                else if (type == "Digital")
                {
                    if (!getFormNumber(fields, "fileSize", extraValue) ||
                        extraValue <= 0)
                    {
                        sendResponse(clientSocket, "status=error&error=Invalid+file+size");
                        return;
                    }

                    inventory.addProduct(
                        std::make_unique<DigitalProduct>(
                            id, name, price, quantity, extraValue));
                }
                else
                {
                    sendResponse(clientSocket, "status=error&error=Unknown+product+type");
                    return;
                }

                sendResponse(clientSocket, "status=ok&success=1");
            }
            catch (const std::exception &error)
            {
                sendResponse(clientSocket, "status=error&error=" + urlEncode(error.what()));
            }

            return;
        }

        if (method == "GET" && path == "/api/products")
        {
            std::ostringstream payload;
            const auto &products = inventory.getProducts();

            for (size_t i = 0; i < products.size(); ++i)
            {
                const auto &product = products[i];

                if (i > 0)
                {
                    payload << "\n";
                }

                payload << "id=" << product->getId()
                        << "&name=" << urlEncode(product->getName())
                        << "&price=" << product->getPrice()
                        << "&quantity=" << product->getQuantity()
                        << "&type=" << urlEncode(product->getType());
            }

            sendResponse(clientSocket, payload.str());
            return;
        }

        if (method == "GET" && path == "/api/customers")
        {
            std::ostringstream payload;
            const auto &customers = customerManager.getCustomers();

            for (size_t i = 0; i < customers.size(); ++i)
            {
                if (i > 0)
                    payload << "\n";

                const auto &customer = customers[i];

                payload << "id=" << customer.getId()
                        << "&name=" << urlEncode(customer.getName())
                        << "&email=" << urlEncode(customer.getEmail())
                        << "&phone=" << urlEncode(customer.getPhone());
            }

            sendResponse(clientSocket, payload.str());
            return;
        }

        if (method == "POST" && path == "/api/customers")
        {
            std::string body = request.substr(bodyStart, contentLength);
            auto fields = parsePhpForm(body);

            std::string name, email, phone;
            double idValue;

            if (!getFormNumber(fields, "id", idValue) ||
                !getFormString(fields, "name", name) ||
                !getFormString(fields, "email", email) ||
                !getFormString(fields, "phone", phone))
            {
                sendResponse(clientSocket, "status=error&error=Invalid+customer+data");
                return;
            }

            if (idValue < 1 || idValue > 2147483647 ||
                idValue != static_cast<int>(idValue) ||
                name.empty() || email.empty() || phone.empty())
            {
                sendResponse(clientSocket, "status=error&error=Invalid+customer+values");
                return;
            }

            int id = static_cast<int>(idValue);

            if (customerManager.customerExists(id))
            {
                sendResponse(clientSocket, "status=error&error=Customer+ID+already+exists");
                return;
            }

            try
            {
                customerManager.addCustomer(Customer(id, name, email, phone));
                sendResponse(clientSocket, "status=ok&success=1");
            }
            catch (const std::exception &error)
            {
                sendResponse(clientSocket, "status=error&error=" + urlEncode(error.what()));
            }
            return;
        }

        if (method == "PUT" && path.find("/api/customers/") == 0)
        {
            try
            {
                int id = std::stoi(path.substr(std::string("/api/customers/").size()));

                if (id <= 0)
                {
                    sendResponse(clientSocket, "status=error&error=Invalid+customer+ID");
                    return;
                }

                if (!customerManager.customerExists(id))
                {
                    sendResponse(clientSocket, "status=error&error=Customer+not+found");
                    return;
                }

                std::string body = request.substr(bodyStart, contentLength);
                auto fields = parsePhpForm(body);

                std::string name, email, phone;

                if (!getFormString(fields, "name", name) ||
                    !getFormString(fields, "email", email) ||
                    !getFormString(fields, "phone", phone) ||
                    name.empty() || email.empty() || phone.empty())
                {
                    sendResponse(clientSocket, "status=error&error=Invalid+customer+data");
                    return;
                }

                customerManager.removeCustomer(id);
                customerManager.addCustomer(Customer(id, name, email, phone));

                sendResponse(clientSocket, "status=ok&success=1");
            }
            catch (...)
            {
                sendResponse(clientSocket, "status=error&error=Customer+update+failed");
            }

            return;
        }

        if (method == "DELETE" && path.find("/api/customers/") == 0)
        {
            try
            {
                int id = std::stoi(path.substr(std::string("/api/customers/").size()));

                if (!customerManager.removeCustomer(id))
                {
                    sendResponse(clientSocket, "status=error&error=Customer+not+found");
                    return;
                }

                sendResponse(clientSocket, "status=ok&success=1");
            }
            catch (...)
            {
                sendResponse(clientSocket, "status=error&error=Invalid+customer+ID");
            }

            return;
        }
if (method == "GET" && path == "/api/orders")
        {
            std::ostringstream payload;
            const auto &orders = orderManager.getOrders();

            for (size_t i = 0; i < orders.size(); ++i)
            {
                if (i > 0)
                    payload << "\n";

                const auto &order = orders[i];
                payload << "id=" << order.getId()
                        << "&customerId=" << order.getCustomerId()
                        << "&status=" << urlEncode(order.getStatus())
                        << "&itemsCount=" << order.getItems().size()
                        << "&total=" << std::fixed << std::setprecision(2) << order.calculateTotal();
            }

            sendResponse(clientSocket, payload.str());
            return;
        }

        if (method == "POST" && path == "/api/orders")
        {
            std::string body = request.substr(bodyStart, contentLength);
            auto fields = parsePhpForm(body);

            double idVal, customerIdVal, productIdVal, quantityVal;

            if (!getFormNumber(fields, "id", idVal) ||
                !getFormNumber(fields, "customerId", customerIdVal) ||
                !getFormNumber(fields, "productId", productIdVal) ||
                !getFormNumber(fields, "quantity", quantityVal))
            {
                sendResponse(clientSocket, "status=error&error=Invalid+order+data");
                return;
            }

            int id = static_cast<int>(idVal);
            int customerId = static_cast<int>(customerIdVal);
            int productId = static_cast<int>(productIdVal);
            int quantity = static_cast<int>(quantityVal);

            if (id <= 0 || customerId <= 0 || productId <= 0 || quantity <= 0)
            {
                sendResponse(clientSocket, "status=error&error=Invalid+order+values");
                return;
            }

            if (orderManager.orderExists(id))
            {
                sendResponse(clientSocket, "status=error&error=Order+ID+already+exists");
                return;
            }

            if (!customerManager.customerExists(customerId))
            {
                sendResponse(clientSocket, "status=error&error=Customer+not+found");
                return;
            }

            Product *product = inventory.findProduct(productId);
            if (product == nullptr)
            {
                sendResponse(clientSocket, "status=error&error=Product+not+found");
                return;
            }

            if (product->getQuantity() < quantity)
            {
                sendResponse(clientSocket, "status=error&error=Not+enough+stock");
                return;
            }

            try
            {
                Order order(id, customerId);
                order.addItem(OrderItem(productId, quantity, product->getPrice()));
                product->setQuantity(product->getQuantity() - quantity);
                orderManager.addOrder(order);

                sendResponse(clientSocket, "status=ok&success=1");
            }
            catch (const std::exception &error)
            {
                sendResponse(clientSocket, "status=error&error=" + urlEncode(error.what()));
            }
            return;
        }

        if (method == "DELETE" && path.find("/api/orders/") == 0)
        {
            try
            {
                int id = std::stoi(path.substr(std::string("/api/orders/").size()));
                if (!orderManager.removeOrder(id))
                {
                    sendResponse(clientSocket, "status=error&error=Order+not+found");
                    return;
                }

                sendResponse(clientSocket, "status=ok&success=1");
            }
            catch (...)
            {
                sendResponse(clientSocket, "status=error&error=Invalid+order+ID");
            }
            return;
        }
        if (method == "POST" && path == "/api/serialization/save-txt")
        {
            bool ok = SerializationManager::saveToText(
                "inventory_data.txt", inventory, customerManager, orderManager);

            sendResponse(clientSocket, ok ? "status=ok&format=txt&file=inventory_data.txt"
                                          : "status=error&error=Failed+to+save+TXT");
            return;
        }

        if (method == "POST" && path == "/api/serialization/load-txt")
        {
            bool ok = SerializationManager::loadFromText(
                "inventory_data.txt", inventory, customerManager, orderManager);

            sendResponse(clientSocket, ok ? "status=ok&format=txt&file=inventory_data.txt"
                                          : "status=error&error=Failed+to+load+TXT");
            return;
        }

        if (method == "POST" && path == "/api/serialization/save-bin")
        {
            bool ok = SerializationManager::saveToBinary(
                "inventory_data.bin", inventory, customerManager, orderManager);

            sendResponse(clientSocket, ok ? "status=ok&format=bin&file=inventory_data.bin"
                                          : "status=error&error=Failed+to+save+BIN");
            return;
        }

        if (method == "POST" && path == "/api/serialization/load-bin")
        {
            bool ok = SerializationManager::loadFromBinary(
                "inventory_data.bin", inventory, customerManager, orderManager);

            sendResponse(clientSocket, ok ? "status=ok&format=bin&file=inventory_data.bin"
                                          : "status=error&error=Failed+to+load+BIN");
            return;
        }

        if (path == "/")
        {
            path = "/index.html";
        }

        size_t queryPosition = path.find('?');

        if (queryPosition != std::string::npos)
        {
            path = path.substr(0, queryPosition);
        }

        if (path.find("..") != std::string::npos)
        {
            return;
        }

        fs::path filePath = fs::path("frontend") / path.substr(1);

        std::ifstream file(filePath, std::ios::binary);

        if (!file.is_open())
        {
            std::string response =
                "HTTP/1.1 404 Not Found\r\n"
                "Content-Length: 0\r\n"
                "Connection: close\r\n\r\n";

            send(
                clientSocket,
                response.c_str(),
                static_cast<int>(response.size()),
                0);

            return;
        }

        std::ostringstream contentStream;
        contentStream << file.rdbuf();

        std::string content = contentStream.str();

        std::string contentType = "text/plain";

        if (filePath.extension() == ".html")
        {
            contentType = "text/html; charset=utf-8";
        }
        else if (filePath.extension() == ".css")
        {
            contentType = "text/css; charset=utf-8";
        }
        else if (filePath.extension() == ".js")
        {
            contentType = "application/javascript; charset=utf-8";
        }
        else if (filePath.extension() == ".png")
        {
            contentType = "image/png";
        }
        else if (filePath.extension() == ".jpg" ||
                 filePath.extension() == ".jpeg")
        {
            contentType = "image/jpeg";
        }

        std::string header =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: " +
            contentType + "\r\n" +
            "Content-Length: " + std::to_string(content.size()) + "\r\n" +
            "Connection: close\r\n\r\n";

        std::string response = header + content;

        size_t totalSent = 0;

        while (totalSent < response.size())
        {
            int sent = send(
                clientSocket,
                response.data() + totalSent,
                static_cast<int>(response.size() - totalSent),
                0);

            if (sent == SOCKET_ERROR || sent == 0)
            {
                break;
            }

            totalSent += sent;
        }
    }

}