#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Product
{
    int id = 0;
    std::string name;
    std::string category;
    double price = 0.0;
    int quantity = 0;
    int reorderLevel = 5;
    std::string updatedAt;
};

static const std::string kInventoryFile = "inventory.txt";

std::string nowTimestamp()
{
    std::time_t now = std::time(nullptr);
    std::tm *tmPtr = std::localtime(&now);
    if (!tmPtr)
    {
        return "2026-01-01 00:00:00";
    }
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tmPtr);
    return std::string(buf);
}

std::string trim(const std::string &s)
{
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])))
    {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1])))
    {
        --end;
    }
    return s.substr(start, end - start);
}

std::string toLower(std::string s)
{
    for (size_t i = 0; i < s.size(); ++i)
    {
        s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    }
    return s;
}

std::string sanitizeField(const std::string &s)
{
    std::string out = trim(s);
    for (size_t i = 0; i < out.size(); ++i)
    {
        if (out[i] == '|')
        {
            out[i] = '/';
        }
    }
    return out;
}

void clearInputStream()
{
    std::cin.clear();
    std::cin.ignore(10000, '\n');
}

void saveInventory(const std::vector<Product> &items)
{
    std::ofstream out(kInventoryFile.c_str(), std::ios::out | std::ios::trunc);
    if (!out)
    {
        std::cerr << "Error: Could not write to " << kInventoryFile << "\n";
        return;
    }

    for (size_t i = 0; i < items.size(); ++i)
    {
        const Product &p = items[i];
        out << p.id << "|"
            << p.name << "|"
            << p.category << "|"
            << p.price << "|"
            << p.quantity << "|"
            << p.reorderLevel << "|"
            << p.updatedAt << "\n";
    }
}

std::vector<Product> loadInventory()
{
    std::vector<Product> items;
    std::ifstream in(kInventoryFile.c_str());
    if (!in.good())
    {
        saveInventory(items);
        return items;
    }

    std::string line;
    while (std::getline(in, line))
    {
        line = trim(line);
        if (line.empty())
            continue;

        std::stringstream ss(line);
        std::string fId, fName, fCat, fPrice, fQty, fReorder, fUpdated;

        if (!std::getline(ss, fId, '|'))
            continue;
        if (!std::getline(ss, fName, '|'))
            continue;
        if (!std::getline(ss, fCat, '|'))
            continue;
        if (!std::getline(ss, fPrice, '|'))
            continue;
        if (!std::getline(ss, fQty, '|'))
            continue;
        if (!std::getline(ss, fReorder, '|'))
            continue;
        if (!std::getline(ss, fUpdated))
            continue;

        try
        {
            Product p;
            p.id = std::stoi(trim(fId));
            p.name = trim(fName);
            p.category = trim(fCat);
            p.price = std::stod(trim(fPrice));
            p.quantity = std::stoi(trim(fQty));
            p.reorderLevel = std::stoi(trim(fReorder));
            p.updatedAt = trim(fUpdated);

            if (p.id > 0 && !p.name.empty() && p.price >= 0.0 && p.quantity >= 0)
            {
                items.push_back(p);
            }
        }
        catch (...)
        {
            // Skip malformed row gracefully
        }
    }
    return items;
}

int nextProductId(const std::vector<Product> &items)
{
    int maxId = 0;
    for (size_t i = 0; i < items.size(); ++i)
    {
        if (items[i].id > maxId)
        {
            maxId = items[i].id;
        }
    }
    return maxId + 1;
}

void addProduct()
{
    std::string name, category;
    double price = 0.0;
    int quantity = 0, reorderLevel = 5;

    std::cout << "Enter product name: ";
    std::getline(std::cin, name);
    name = sanitizeField(name);
    if (name.empty())
    {
        std::cout << "Product name cannot be empty.\n";
        return;
    }

    std::cout << "Enter category (e.g. Electronics, Grocery, Stationery): ";
    std::getline(std::cin, category);
    category = sanitizeField(category);
    if (category.empty())
    {
        category = "General";
    }

    std::cout << "Enter unit price: ";
    if (!(std::cin >> price) || price < 0.0)
    {
        std::cout << "Invalid price.\n";
        clearInputStream();
        return;
    }

    std::cout << "Enter opening quantity: ";
    if (!(std::cin >> quantity) || quantity < 0)
    {
        std::cout << "Invalid quantity.\n";
        clearInputStream();
        return;
    }

    std::cout << "Enter low-stock alert threshold (default 5): ";
    if (!(std::cin >> reorderLevel) || reorderLevel < 0)
    {
        reorderLevel = 5;
    }
    clearInputStream();

    std::vector<Product> items = loadInventory();
    Product p;
    p.id = nextProductId(items);
    p.name = name;
    p.category = category;
    p.price = price;
    p.quantity = quantity;
    p.reorderLevel = reorderLevel;
    p.updatedAt = nowTimestamp();

    items.push_back(p);
    saveInventory(items);
    std::cout << "Product added successfully (ID: " << p.id << ").\n";
}

void viewProducts(bool lowStockOnly)
{
    std::vector<Product> items = loadInventory();
    bool shown = false;
    double totalStockValue = 0.0;

    std::cout << "\n--- " << (lowStockOnly ? "Low-Stock Items" : "All Inventory Items") << " ---\n";
    std::cout << std::fixed << std::setprecision(2);

    for (size_t i = 0; i < items.size(); ++i)
    {
        const Product &p = items[i];
        bool isLow = (p.quantity <= p.reorderLevel);
        if (lowStockOnly && !isLow)
            continue;

        shown = true;
        double lineValue = p.price * p.quantity;
        totalStockValue += lineValue;

        std::cout << "[" << p.id << "] " << p.name
                  << " | Cat: " << p.category
                  << " | Price: " << p.price
                  << " | Stock: " << p.quantity
                  << " | Value: " << lineValue;
        if (isLow)
        {
            std::cout << " [LOW STOCK]";
        }
        std::cout << " | Updated: " << p.updatedAt << "\n";
    }

    if (!shown)
    {
        std::cout << (lowStockOnly ? "No items are low on stock.\n" : "No products in inventory.\n");
        return;
    }

    if (!lowStockOnly)
    {
        std::cout << "Total Inventory Value: " << totalStockValue << "\n";
    }
}

void adjustStock(bool isAdd)
{
    int id = 0, delta = 0;
    std::cout << "Enter Product ID: ";
    if (!(std::cin >> id) || id <= 0)
    {
        std::cout << "Invalid Product ID.\n";
        clearInputStream();
        return;
    }

    std::cout << (isAdd ? "Enter quantity to add: " : "Enter quantity sold/removed: ");
    if (!(std::cin >> delta) || delta <= 0)
    {
        std::cout << "Quantity must be a positive number.\n";
        clearInputStream();
        return;
    }
    clearInputStream();

    std::vector<Product> items = loadInventory();
    for (size_t i = 0; i < items.size(); ++i)
    {
        if (items[i].id == id)
        {
            if (!isAdd && delta > items[i].quantity)
            {
                std::cout << "Insufficient stock. Available quantity: " << items[i].quantity << "\n";
                return;
            }

            items[i].quantity = isAdd ? (items[i].quantity + delta) : (items[i].quantity - delta);
            items[i].updatedAt = nowTimestamp();
            saveInventory(items);

            if (!isAdd)
            {
                double saleTotal = items[i].price * delta;
                std::cout << std::fixed << std::setprecision(2);
                std::cout << "Stock deducted. Sale amount: " << saleTotal
                          << " | Remaining stock: " << items[i].quantity << "\n";
            }
            else
            {
                std::cout << "Stock updated. New quantity: " << items[i].quantity << "\n";
            }

            if (items[i].quantity <= items[i].reorderLevel)
            {
                std::cout << "Alert: '" << items[i].name << "' is at or below low-stock threshold ("
                          << items[i].reorderLevel << ").\n";
            }
            return;
        }
    }

    std::cout << "Product with ID " << id << " not found.\n";
}

void searchProduct()
{
    std::string query;
    std::cout << "Enter product name or category to search: ";
    std::getline(std::cin, query);
    query = toLower(trim(query));
    if (query.empty())
    {
        std::cout << "Search keyword cannot be empty.\n";
        return;
    }

    std::vector<Product> items = loadInventory();
    bool found = false;
    std::cout << std::fixed << std::setprecision(2);

    for (size_t i = 0; i < items.size(); ++i)
    {
        const Product &p = items[i];
        if (toLower(p.name).find(query) != std::string::npos ||
            toLower(p.category).find(query) != std::string::npos)
        {
            found = true;
            std::cout << "[" << p.id << "] " << p.name
                      << " | Cat: " << p.category
                      << " | Price: " << p.price
                      << " | Stock: " << p.quantity << "\n";
        }
    }

    if (!found)
    {
        std::cout << "No matching products found for '" << query << "'.\n";
    }
}

void deleteProduct()
{
    int id = 0;
    std::cout << "Enter Product ID to delete: ";
    if (!(std::cin >> id) || id <= 0)
    {
        std::cout << "Invalid Product ID.\n";
        clearInputStream();
        return;
    }
    clearInputStream();

    std::vector<Product> items = loadInventory();
    std::vector<Product> updated;
    bool removed = false;

    for (size_t i = 0; i < items.size(); ++i)
    {
        if (items[i].id == id)
        {
            removed = true;
        }
        else
        {
            updated.push_back(items[i]);
        }
    }

    if (!removed)
    {
        std::cout << "Product with ID " << id << " not found.\n";
        return;
    }

    saveInventory(updated);
    std::cout << "Product deleted (ID: " << id << ").\n";
}

void printMenu()
{
    std::cout << "\n=== Inventory & Stock Management ===\n"
              << "1. Add Product\n"
              << "2. View All Products\n"
              << "3. Restock Product (+Qty)\n"
              << "4. Sell / Deduct Stock (-Qty)\n"
              << "5. View Low-Stock Alerts\n"
              << "6. Search Product\n"
              << "7. Delete Product\n"
              << "8. Exit\n"
              << "Enter choice: ";
}

int main()
{
    while (true)
    {
        printMenu();
        int choice = 0;
        if (!(std::cin >> choice))
        {
            std::cout << "Please enter a valid number (1-8).\n";
            clearInputStream();
            continue;
        }
        clearInputStream();

        switch (choice)
        {
        case 1:
            addProduct();
            break;
        case 2:
            viewProducts(false);
            break;
        case 3:
            adjustStock(true);
            break;
        case 4:
            adjustStock(false);
            break;
        case 5:
            viewProducts(true);
            break;
        case 6:
            searchProduct();
            break;
        case 7:
            deleteProduct();
            break;
        case 8:
            std::cout << "Exiting Inventory System.\n";
            return 0;
        default:
            std::cout << "Invalid option. Choose between 1 and 8.\n";
            break;
        }
    }
}