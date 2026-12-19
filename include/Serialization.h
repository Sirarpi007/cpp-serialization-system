#pragma once

#include "Managers.h"

#include <string>

namespace Shop
{

    class SerializationManager
    {
    private:
        static constexpr int FORMAT_VERSION = 1;
        static void validateData(
            const Inventory &inventory,
            const CustomerManager &customers,
            const OrderManager &orders);

    public:
        static bool saveToText(
            const std::string &filename,
            const Inventory &inventory,
            const CustomerManager &customers,
            const OrderManager &orders);

        static bool loadFromText(
            const std::string &filename,
            Inventory &inventory,
            CustomerManager &customers,
            OrderManager &orders);

        static bool saveToBinary(
            const std::string &filename,
            const Inventory &inventory,
            const CustomerManager &customers,
            const OrderManager &orders);

        static bool loadFromBinary(
            const std::string &filename,
            Inventory &inventory,
            CustomerManager &customers,
            OrderManager &orders);
    };

}