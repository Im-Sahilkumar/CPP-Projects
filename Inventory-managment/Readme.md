# Inventory & Stock Management System (C++)

A menu-driven console inventory tracker built in C++ using only standard library headers (`<iostream>`, `<fstream>`, `<sstream>`, `<string>`, `<vector>`, `<ctime>`, `<cctype>`, `<iomanip>`, `<cstdlib>`). Product records are saved locally in `inventory.txt` so stock levels persist across runs.

## Features

- Add new products with name, category, unit price, opening stock, and reorder threshold
- Restock existing items or deduct stock on sales with automatic total calculation
- Flag items that fall at or below their low-stock threshold
- View all inventory items along with total stock valuation
- Search products by name or category and delete discontinued items

## How to Compile and Run

Compile `inventory_system.cpp` inside your project folder:

```bash
g++ inventory_system.cpp -o inventory_system