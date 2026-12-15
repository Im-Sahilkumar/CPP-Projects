# Expense Tracker (C++)

A menu-driven console expense and income tracker built in C++ using only standard library headers (`<iostream>`, `<fstream>`, `<sstream>`, `<string>`, `<vector>`, `<ctime>`, `<cctype>`, `<iomanip>`, `<cstdlib>`). Transactions are stored locally in `expenses.txt` so data persists across sessions.

## Features

- Add income and expense entries with amount, category, and optional note
- Automatic date stamping and unique ID generation
- View all transactions or filter expenses only
- Calculate total income, total expenses, net balance, and category-wise expense totals
- Delete transactions by ID and handle invalid inputs or malformed file lines safely

## How to Compile and Run

Compile `expense_tracker.cpp` inside your project folder:

```bash
g++ expense_tracker.cpp -o expense_tracker