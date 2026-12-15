# Contact & Notes Manager CLI (C++)

A menu-driven command-line utility for managing contacts and quick notes in C++ using only standard library headers (`<iostream>`, `<fstream>`, `<sstream>`, `<string>`, `<vector>`, `<ctime>`, `<cctype>`, `<cstdlib>`). Both contacts and notes are stored in `contacts_notes.txt` in the current working directory.

## Features

- Add, list, search, and delete contacts (`name`, `phone`, `email`, `tag`)
- Add, list, search, and delete notes (`title`, `tag`, `content`)
- Search across names, phone numbers, emails, tags, and note text
- Automatic timestamp updates and unique IDs for contacts and notes
- Persists data in `contacts_notes.txt` and skips malformed lines safely

## How to Compile and Run

Compile `contacts_notes_cli.cpp` inside your project folder:

```bash
g++ contacts_notes_cli.cpp -o contacts_notes_cli