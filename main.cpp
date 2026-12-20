#include "include/Server.h"
#include "include/Serialization.h"

#include <iostream>
#include <filesystem>

int main()
{
    try
    {
        Shop::Inventory inventory;
        Shop::CustomerManager customerManager;
        Shop::OrderManager orderManager;

        try
        {
            if (std::filesystem::exists("inventory_data.bin"))
            {
                if (Shop::SerializationManager::loadFromBinary(
                        "inventory_data.bin",
                        inventory,
                        customerManager,
                        orderManager))
                {
                    std::cout << "Loaded from inventory_data.bin\n";
                }
            }
            else if (std::filesystem::exists("inventory_data.txt"))
            {
                if (Shop::SerializationManager::loadFromText(
                        "inventory_data.txt",
                        inventory,
                        customerManager,
                        orderManager))
                {
                    std::cout << "Loaded from inventory_data.txt\n";
                }
            }
        }
        catch (const std::exception &e)
        {
            std::cerr << "Warning: failed to load saved data: " << e.what() << '\n';
        }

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