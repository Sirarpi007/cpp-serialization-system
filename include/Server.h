#pragma once

#include "Managers.h"

#include <string>
#include <cstdint>

namespace Shop
{

    class HttpServer
    {
    private:
        Inventory &inventory;
        CustomerManager &customerManager;
        OrderManager &orderManager;

        bool running;

        void handleClient(std::uintptr_t clientSocket);

    public:
        HttpServer(
            Inventory &inventory,
            CustomerManager &customerManager,
            OrderManager &orderManager);

        void start(int port = 8080);
    };

}