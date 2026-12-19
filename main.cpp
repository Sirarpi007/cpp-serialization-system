#include "include/Server.h"

#include <iostream>

int main()
{
    try
    {
        Shop::Inventory inventory;
        Shop::CustomerManager customerManager;
        Shop::OrderManager orderManager;

        Shop::HttpServer server(
            inventory,
            customerManager,
            orderManager);

        server.start(8080);
    }
    catch (const std::exception &error)
    {
        std::cerr << "Application error: "
                  << error.what() << '\n';

        return 1;
    }

    return 0;
}