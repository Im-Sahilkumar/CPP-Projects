#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Contact
{
    int id = 0;
    std::string name;
    std::string phone;
    std::string email;
    std::string tag;
    std::string updatedAt;
};

struct Note
{
    int id = 0;
    std::string title;
    std::string tag;
    std::string content;
    std::string updatedAt;
};

static const std::string kDataFile = "contacts_notes.txt";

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

// Sanitize '|' and newlines so line-based storage stays intact
std::string sanitizeText(const std::string &s)
{
    std::string out;
    for (size_t i = 0; i < s.size(); ++i)
    {
        char c = s[i];
        if (c == '|')
        {
            out.push_back('/');
        }
        else if (c == '\n' || c == '\r')
        {
            out.push_back(' ');
        }
        else
        {
            out.push_back(c);
        }
    }
    return trim(out);
}

void clearInputStream()
{
    std::cin.clear();
    std::cin.ignore(10000, '\n');
}

void saveData(const std::vector<Contact> &contacts, const std::vector<Note> &notes)
{
    std::ofstream out(kDataFile.c_str(), std::ios::out | std::ios::trunc);
    if (!out)
    {
        std::cerr << "Error: Could not write to " << kDataFile << "\n";
        return;
    }

    for (size_t i = 0; i < contacts.size(); ++i)
    {
        const Contact &c = contacts[i];
        out << "C|" << c.id << "|" << c.name << "|" << c.phone << "|"
            << c.email << "|" << c.tag << "|" << c.updatedAt << "\n";
    }

    for (size_t i = 0; i < notes.size(); ++i)
    {
        const Note &n = notes[i];
        out << "N|" << n.id << "|" << n.title << "|" << n.tag << "|"
            << n.content << "|" << n.updatedAt << "\n";
    }
}

void loadData(std::vector<Contact> &contacts, std::vector<Note> &notes)
{
    contacts.clear();
    notes.clear();

    std::ifstream in(kDataFile.c_str());
    if (!in.good())
    {
        saveData(contacts, notes);
        return;
    }

    std::string line;
    while (std::getline(in, line))
    {
        line = trim(line);
        if (line.empty())
            continue;

        std::stringstream ss(line);
        std::string kind;
        if (!std::getline(ss, kind, '|'))
            continue;
        kind = trim(kind);

        try
        {
            if (kind == "C")
            {
                std::string fId, fName, fPhone, fEmail, fTag, fUpdated;
                if (!std::getline(ss, fId, '|'))
                    continue;
                if (!std::getline(ss, fName, '|'))
                    continue;
                if (!std::getline(ss, fPhone, '|'))
                    continue;
                if (!std::getline(ss, fEmail, '|'))
                    continue;
                if (!std::getline(ss, fTag, '|'))
                    continue;
                if (!std::getline(ss, fUpdated))
                    continue;

                Contact c;
                c.id = std::stoi(trim(fId));
                c.name = trim(fName);
                c.phone = trim(fPhone);
                c.email = trim(fEmail);
                c.tag = trim(fTag);
                c.updatedAt = trim(fUpdated);

                if (c.id > 0 && !c.name.empty())
                {
                    contacts.push_back(c);
                }
            }
            else if (kind == "N")
            {
                std::string fId, fTitle, fTag, fContent, fUpdated;
                if (!std::getline(ss, fId, '|'))
                    continue;
                if (!std::getline(ss, fTitle, '|'))
                    continue;
                if (!std::getline(ss, fTag, '|'))
                    continue;
                if (!std::getline(ss, fContent, '|'))
                    continue;
                if (!std::getline(ss, fUpdated))
                    continue;

                Note n;
                n.id = std::stoi(trim(fId));
                n.title = trim(fTitle);
                n.tag = trim(fTag);
                n.content = trim(fContent);
                n.updatedAt = trim(fUpdated);

                if (n.id > 0 && !n.title.empty())
                {
                    notes.push_back(n);
                }
            }
        }
        catch (...)
        {
            // Skip malformed line gracefully
        }
    }
}

int nextContactId(const std::vector<Contact> &contacts)
{
    int maxId = 0;
    for (size_t i = 0; i < contacts.size(); ++i)
    {
        if (contacts[i].id > maxId)
            maxId = contacts[i].id;
    }
    return maxId + 1;
}

int nextNoteId(const std::vector<Note> &notes)
{
    int maxId = 0;
    for (size_t i = 0; i < notes.size(); ++i)
    {
        if (notes[i].id > maxId)
            maxId = notes[i].id;
    }
    return maxId + 1;
}

void addContact(std::vector<Contact> &contacts, std::vector<Note> &notes)
{
    std::string name, phone, email, tag;

    std::cout << "Enter contact name: ";
    std::getline(std::cin, name);
    name = sanitizeText(name);
    if (name.empty())
    {
        std::cout << "Name cannot be empty.\n";
        return;
    }

    std::cout << "Enter phone number: ";
    std::getline(std::cin, phone);
    phone = sanitizeText(phone);
    if (phone.empty())
    {
        phone = "-";
    }

    std::cout << "Enter email (optional): ";
    std::getline(std::cin, email);
    email = sanitizeText(email);
    if (email.empty())
    {
        email = "-";
    }

    std::cout << "Enter tag (e.g. Work, College, Friend): ";
    std::getline(std::cin, tag);
    tag = sanitizeText(tag);
    if (tag.empty())
    {
        tag = "General";
    }

    Contact c;
    c.id = nextContactId(contacts);
    c.name = name;
    c.phone = phone;
    c.email = email;
    c.tag = tag;
    c.updatedAt = nowTimestamp();

    contacts.push_back(c);
    saveData(contacts, notes);
    std::cout << "Contact saved (ID: " << c.id << ").\n";
}

void listContacts(const std::vector<Contact> &contacts)
{
    if (contacts.empty())
    {
        std::cout << "No contacts found.\n";
        return;
    }

    std::cout << "\n--- Contacts ---\n";
    for (size_t i = 0; i < contacts.size(); ++i)
    {
        const Contact &c = contacts[i];
        std::cout << "[" << c.id << "] " << c.name
                  << " | Phone: " << c.phone
                  << " | Email: " << c.email
                  << " | Tag: " << c.tag
                  << " | Updated: " << c.updatedAt << "\n";
    }
}

void searchContacts(const std::vector<Contact> &contacts)
{
    std::string q;
    std::cout << "Search by name, phone, email, or tag: ";
    std::getline(std::cin, q);
    q = toLower(trim(q));
    if (q.empty())
    {
        std::cout << "Search query cannot be empty.\n";
        return;
    }

    bool found = false;
    for (size_t i = 0; i < contacts.size(); ++i)
    {
        const Contact &c = contacts[i];
        if (toLower(c.name).find(q) != std::string::npos ||
            toLower(c.phone).find(q) != std::string::npos ||
            toLower(c.email).find(q) != std::string::npos ||
            toLower(c.tag).find(q) != std::string::npos)
        {
            found = true;
            std::cout << "[" << c.id << "] " << c.name
                      << " | Phone: " << c.phone
                      << " | Email: " << c.email
                      << " | Tag: " << c.tag << "\n";
        }
    }

    if (!found)
    {
        std::cout << "No matching contacts found.\n";
    }
}

void deleteContact(std::vector<Contact> &contacts, std::vector<Note> &notes)
{
    int id = 0;
    std::cout << "Enter Contact ID to delete: ";
    if (!(std::cin >> id) || id <= 0)
    {
        std::cout << "Invalid ID.\n";
        clearInputStream();
        return;
    }
    clearInputStream();

    std::vector<Contact> updated;
    bool removed = false;
    for (size_t i = 0; i < contacts.size(); ++i)
    {
        if (contacts[i].id == id)
        {
            removed = true;
        }
        else
        {
            updated.push_back(contacts[i]);
        }
    }

    if (!removed)
    {
        std::cout << "Contact with ID " << id << " not found.\n";
        return;
    }

    contacts = updated;
    saveData(contacts, notes);
    std::cout << "Contact deleted (ID: " << id << ").\n";
}

void addNote(std::vector<Contact> &contacts, std::vector<Note> &notes)
{
    std::string title, tag, content;

    std::cout << "Enter note title: ";
    std::getline(std::cin, title);
    title = sanitizeText(title);
    if (title.empty())
    {
        std::cout << "Note title cannot be empty.\n";
        return;
    }

    std::cout << "Enter tag (e.g. Study, Idea, Todo): ";
    std::getline(std::cin, tag);
    tag = sanitizeText(tag);
    if (tag.empty())
    {
        tag = "General";
    }

    std::cout << "Enter note content: ";
    std::getline(std::cin, content);
    content = sanitizeText(content);
    if (content.empty())
    {
        std::cout << "Note content cannot be empty.\n";
        return;
    }

    Note n;
    n.id = nextNoteId(notes);
    n.title = title;
    n.tag = tag;
    n.content = content;
    n.updatedAt = nowTimestamp();

    notes.push_back(n);
    saveData(contacts, notes);
    std::cout << "Note saved (ID: " << n.id << ").\n";
}

void listNotes(const std::vector<Note> &notes)
{
    if (notes.empty())
    {
        std::cout << "No notes found.\n";
        return;
    }

    std::cout << "\n--- Notes ---\n";
    for (size_t i = 0; i < notes.size(); ++i)
    {
        const Note &n = notes[i];
        std::cout << "[" << n.id << "] " << n.title
                  << " (" << n.tag << ") - " << n.content
                  << " | Updated: " << n.updatedAt << "\n";
    }
}

void searchNotes(const std::vector<Note> &notes)
{
    std::string q;
    std::cout << "Search notes by title, tag, or content: ";
    std::getline(std::cin, q);
    q = toLower(trim(q));
    if (q.empty())
    {
        std::cout << "Search query cannot be empty.\n";
        return;
    }

    bool found = false;
    for (size_t i = 0; i < notes.size(); ++i)
    {
        const Note &n = notes[i];
        if (toLower(n.title).find(q) != std::string::npos ||
            toLower(n.tag).find(q) != std::string::npos ||
            toLower(n.content).find(q) != std::string::npos)
        {
            found = true;
            std::cout << "[" << n.id << "] " << n.title
                      << " (" << n.tag << ") - " << n.content << "\n";
        }
    }

    if (!found)
    {
        std::cout << "No matching notes found.\n";
    }
}

void deleteNote(std::vector<Contact> &contacts, std::vector<Note> &notes)
{
    int id = 0;
    std::cout << "Enter Note ID to delete: ";
    if (!(std::cin >> id) || id <= 0)
    {
        std::cout << "Invalid ID.\n";
        clearInputStream();
        return;
    }
    clearInputStream();

    std::vector<Note> updated;
    bool removed = false;
    for (size_t i = 0; i < notes.size(); ++i)
    {
        if (notes[i].id == id)
        {
            removed = true;
        }
        else
        {
            updated.push_back(notes[i]);
        }
    }

    if (!removed)
    {
        std::cout << "Note with ID " << id << " not found.\n";
        return;
    }

    notes = updated;
    saveData(contacts, notes);
    std::cout << "Note deleted (ID: " << id << ").\n";
}

void printMenu()
{
    std::cout << "\n=== Contact & Notes Manager CLI ===\n"
              << "1. Add Contact\n"
              << "2. List All Contacts\n"
              << "3. Search Contacts\n"
              << "4. Delete Contact\n"
              << "5. Add Note\n"
              << "6. List All Notes\n"
              << "7. Search Notes\n"
              << "8. Delete Note\n"
              << "9. Exit\n"
              << "Choose an option: ";
}

int main()
{
    std::vector<Contact> contacts;
    std::vector<Note> notes;
    loadData(contacts, notes);

    while (true)
    {
        printMenu();
        int choice = 0;
        if (!(std::cin >> choice))
        {
            std::cout << "Please enter a valid number (1-9).\n";
            clearInputStream();
            continue;
        }
        clearInputStream();

        switch (choice)
        {
        case 1:
            addContact(contacts, notes);
            break;
        case 2:
            listContacts(contacts);
            break;
        case 3:
            searchContacts(contacts);
            break;
        case 4:
            deleteContact(contacts, notes);
            break;
        case 5:
            addNote(contacts, notes);
            break;
        case 6:
            listNotes(notes);
            break;
        case 7:
            searchNotes(notes);
            break;
        case 8:
            deleteNote(contacts, notes);
            break;
        case 9:
            std::cout << "Exiting Contact & Notes Manager.\n";
            return 0;
        default:
            std::cout << "Invalid choice. Select between 1 and 9.\n";
            break;
        }
    }
}