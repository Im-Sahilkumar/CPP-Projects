#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Transaction
{
    int id = 0;
    std::string type; // "income" or "expense"
    double amount = 0.0;
    std::string category; // e.g., Food, PG Rent, Travel, Salary, Freelance
    std::string note;
    std::string date;
};

static const std::string kDataFile = "expenses.txt";

std::string currentDate()
{
    std::time_t now = std::time(nullptr);
    std::tm *tmPtr = std::localtime(&now);
    if (!tmPtr)
    {
        return "2026-01-01";
    }
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", tmPtr);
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

// Replace '|' so pipe-delimited storage never breaks if user enters '|'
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

void saveTransactions(const std::vector<Transaction> &items)
{
    std::ofstream out(kDataFile.c_str(), std::ios::out | std::ios::trunc);
    if (!out)
    {
        std::cerr << "Error: Could not open " << kDataFile << " for writing.\n";
        return;
    }

    for (size_t i = 0; i < items.size(); ++i)
    {
        const Transaction &t = items[i];
        out << t.id << "|"
            << t.type << "|"
            << t.amount << "|"
            << t.category << "|"
            << t.note << "|"
            << t.date << "\n";
    }
}

std::vector<Transaction> loadTransactions()
{
    std::vector<Transaction> items;
    std::ifstream in(kDataFile.c_str());
    if (!in.good())
    {
        // Create empty file if it doesn't exist yet
        saveTransactions(items);
        return items;
    }

    std::string line;
    while (std::getline(in, line))
    {
        line = trim(line);
        if (line.empty())
            continue;

        std::stringstream ss(line);
        std::string fId, fType, fAmount, fCat, fNote, fDate;

        if (!std::getline(ss, fId, '|'))
            continue;
        if (!std::getline(ss, fType, '|'))
            continue;
        if (!std::getline(ss, fAmount, '|'))
            continue;
        if (!std::getline(ss, fCat, '|'))
            continue;
        if (!std::getline(ss, fNote, '|'))
            continue;
        if (!std::getline(ss, fDate))
            continue;

        try
        {
            Transaction t;
            t.id = std::stoi(trim(fId));
            t.type = toLower(trim(fType));
            t.amount = std::stod(trim(fAmount));
            t.category = trim(fCat);
            t.note = trim(fNote);
            t.date = trim(fDate);

            if (t.id > 0 && (t.type == "income" || t.type == "expense") && t.amount > 0.0)
            {
                items.push_back(t);
            }
        }
        catch (...)
        {
            // Skip malformed line gracefully
        }
    }
    return items;
}

int nextId(const std::vector<Transaction> &items)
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

void clearInputStream()
{
    std::cin.clear();
    std::cin.ignore(10000, '\n');
}

void addTransaction(const std::string &type)
{
    double amount = 0.0;
    std::string category, note;

    std::cout << "Enter amount: ";
    if (!(std::cin >> amount) || amount <= 0.0)
    {
        std::cout << "Invalid amount. Must be greater than 0.\n";
        clearInputStream();
        return;
    }
    clearInputStream();

    std::cout << "Enter category (e.g. Food, PG Rent, Travel, Salary): ";
    std::getline(std::cin, category);
    category = sanitizeField(category);
    if (category.empty())
    {
        category = (type == "income") ? "General Income" : "General";
    }

    std::cout << "Enter short note (optional): ";
    std::getline(std::cin, note);
    note = sanitizeField(note);
    if (note.empty())
    {
        note = "-";
    }

    std::vector<Transaction> items = loadTransactions();
    Transaction t;
    t.id = nextId(items);
    t.type = type;
    t.amount = amount;
    t.category = category;
    t.note = note;
    t.date = currentDate();

    items.push_back(t);
    saveTransactions(items);
    std::cout << (type == "income" ? "Income" : "Expense")
              << " added successfully (ID: " << t.id << ").\n";
}

void viewTransactions(const std::string &filterType)
{
    std::vector<Transaction> items = loadTransactions();
    bool found = false;

    std::cout << "\n--- Transactions ---\n";
    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < items.size(); ++i)
    {
        const Transaction &t = items[i];
        if (filterType.empty() || t.type == filterType)
        {
            found = true;
            char sign = (t.type == "income") ? '+' : '-';
            std::cout << "[" << t.id << "] " << t.date
                      << " | " << sign << t.amount
                      << " | " << t.category
                      << " | " << t.note << "\n";
        }
    }

    if (!found)
    {
        std::cout << "No matching transactions found.\n";
    }
}

void showSummary()
{
    std::vector<Transaction> items = loadTransactions();
    double totalIncome = 0.0;
    double totalExpense = 0.0;

    std::vector<std::string> categories;
    std::vector<double> catTotals;

    for (size_t i = 0; i < items.size(); ++i)
    {
        const Transaction &t = items[i];
        if (t.type == "income")
        {
            totalIncome += t.amount;
        }
        else if (t.type == "expense")
        {
            totalExpense += t.amount;

            size_t idx = categories.size();
            for (size_t c = 0; c < categories.size(); ++c)
            {
                if (toLower(categories[c]) == toLower(t.category))
                {
                    idx = c;
                    break;
                }
            }
            if (idx == categories.size())
            {
                categories.push_back(t.category);
                catTotals.push_back(t.amount);
            }
            else
            {
                catTotals[idx] += t.amount;
            }
        }
    }

    double balance = totalIncome - totalExpense;
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n--- Financial Summary ---\n";
    std::cout << "Total Income  : " << totalIncome << "\n";
    std::cout << "Total Expense : " << totalExpense << "\n";
    std::cout << "Net Balance   : " << balance << "\n";

    if (!categories.empty())
    {
        std::cout << "\nExpense by Category:\n";
        for (size_t i = 0; i < categories.size(); ++i)
        {
            std::cout << "  - " << categories[i] << ": " << catTotals[i] << "\n";
        }
    }
}

void deleteTransaction()
{
    int targetId = 0;
    std::cout << "Enter Transaction ID to delete: ";
    if (!(std::cin >> targetId) || targetId <= 0)
    {
        std::cout << "Invalid ID.\n";
        clearInputStream();
        return;
    }
    clearInputStream();

    std::vector<Transaction> items = loadTransactions();
    std::vector<Transaction> updated;
    bool deleted = false;

    for (size_t i = 0; i < items.size(); ++i)
    {
        if (items[i].id == targetId)
        {
            deleted = true;
        }
        else
        {
            updated.push_back(items[i]);
        }
    }

    if (!deleted)
    {
        std::cout << "Transaction with ID " << targetId << " not found.\n";
        return;
    }

    saveTransactions(updated);
    std::cout << "Transaction deleted (ID: " << targetId << ").\n";
}

void printMenu()
{
    std::cout << "\n=== Expense Tracker (C++) ===\n"
              << "1. Add Income\n"
              << "2. Add Expense\n"
              << "3. View All Transactions\n"
              << "4. View Expenses Only\n"
              << "5. View Summary & Category Breakdown\n"
              << "6. Delete Transaction\n"
              << "7. Exit\n"
              << "Choose an option: ";
}

int main()
{
    while (true)
    {
        printMenu();
        int choice = 0;
        if (!(std::cin >> choice))
        {
            std::cout << "Please enter a valid number (1-7).\n";
            clearInputStream();
            continue;
        }
        clearInputStream();

        switch (choice)
        {
        case 1:
            addTransaction("income");
            break;
        case 2:
            addTransaction("expense");
            break;
        case 3:
            viewTransactions("");
            break;
        case 4:
            viewTransactions("expense");
            break;
        case 5:
            showSummary();
            break;
        case 6:
            deleteTransaction();
            break;
        case 7:
            std::cout << "Exiting Expense Tracker. Bye!\n";
            return 0;
        default:
            std::cout << "Invalid choice. Select between 1 and 7.\n";
            break;
        }
    }
}