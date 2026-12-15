# Task Tracker CLI (C++)

A command-line task manager built in C++ using only standard library headers (`<iostream>`, `<fstream>`, `<sstream>`, `<string>`, `<vector>`, `<ctime>`, `<cctype>`, `<algorithm>`) without any external libraries. Tasks are stored locally in a `tasks.json` file in the current directory.

## Features

- Add, update, and delete tasks
- Mark tasks as `in-progress` or `done`
- List all tasks or filter by status (`todo`, `in-progress`, `done`)
- Automatically creates `tasks.json` if it does not exist
- Handles missing arguments, invalid IDs, and malformed JSON safely

## Task Structure

Each task saved in `tasks.json` includes:

- `id`: Unique integer identifier
- `description`: Task description text
- `status`: `todo` | `in-progress` | `done`
- `createdAt`: Timestamp when the task was created
- `updatedAt`: Timestamp when the task was last updated

## Compile and Run

Compile `track.cpp` inside the project folder:

```bash
g++ -std=c++11 track.cpp -o track