#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Task
{
    int id = 0;
    std::string description;
    std::string status = "todo";
    std::string createdAt;
    std::string updatedAt;
};

static const std::string kFileName = "tasks.json";

std::string nowTimestamp()
{
    std::time_t t = std::time(nullptr);
    std::tm *tmPtr = std::localtime(&t);
    if (!tmPtr)
    {
        return "1970-01-01 00:00:00";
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

std::string escapeJson(const std::string &s)
{
    std::ostringstream out;
    for (unsigned char c : s)
    {
        switch (c)
        {
        case '"':
            out << "\\\"";
            break;
        case '\\':
            out << "\\\\";
            break;
        case '\b':
            out << "\\b";
            break;
        case '\f':
            out << "\\f";
            break;
        case '\n':
            out << "\\n";
            break;
        case '\r':
            out << "\\r";
            break;
        case '\t':
            out << "\\t";
            break;
        default:
            if (c < 0x20)
            {
                out << "\\u00";
                const char hex[] = "0123456789abcdef";
                out << hex[(c >> 4) & 0x0F] << hex[c & 0x0F];
            }
            else
            {
                out << static_cast<char>(c);
            }
        }
    }
    return out.str();
}

void saveTasks(const std::vector<Task> &tasks)
{
    std::ofstream out(kFileName.c_str(), std::ios::out | std::ios::trunc);
    if (!out)
    {
        std::cerr << "Error: Could not write to " << kFileName << "\n";
        std::exit(1);
    }

    out << "[\n";
    for (size_t i = 0; i < tasks.size(); ++i)
    {
        const Task &t = tasks[i];
        out << "  {\n";
        out << "    \"id\": " << t.id << ",\n";
        out << "    \"description\": \"" << escapeJson(t.description) << "\",\n";
        out << "    \"status\": \"" << escapeJson(t.status) << "\",\n";
        out << "    \"createdAt\": \"" << escapeJson(t.createdAt) << "\",\n";
        out << "    \"updatedAt\": \"" << escapeJson(t.updatedAt) << "\"\n";
        out << "  }" << (i + 1 < tasks.size() ? "," : "") << "\n";
    }
    out << "]\n";
}

void skipWs(const std::string &src, size_t &pos)
{
    while (pos < src.size() && std::isspace(static_cast<unsigned char>(src[pos])))
    {
        ++pos;
    }
}

bool parseJsonString(const std::string &src, size_t &pos, std::string &result)
{
    skipWs(src, pos);
    if (pos >= src.size() || src[pos] != '"')
        return false;
    ++pos;

    result.clear();
    while (pos < src.size())
    {
        char c = src[pos++];
        if (c == '"')
            return true;
        if (c == '\\')
        {
            if (pos >= src.size())
                return false;
            char esc = src[pos++];
            switch (esc)
            {
            case '"':
                result.push_back('"');
                break;
            case '\\':
                result.push_back('\\');
                break;
            case '/':
                result.push_back('/');
                break;
            case 'b':
                result.push_back('\b');
                break;
            case 'f':
                result.push_back('\f');
                break;
            case 'n':
                result.push_back('\n');
                break;
            case 'r':
                result.push_back('\r');
                break;
            case 't':
                result.push_back('\t');
                break;
            case 'u':
            {
                if (pos + 4 > src.size())
                    return false;
                std::string hex = src.substr(pos, 4);
                pos += 4;
                unsigned int code = 0;
                std::istringstream hss(hex);
                if (!(hss >> std::hex >> code))
                    return false;
                if (code <= 0x7F)
                {
                    result.push_back(static_cast<char>(code));
                }
                else if (code <= 0x7FF)
                {
                    result.push_back(static_cast<char>(0xC0 | ((code >> 6) & 0x1F)));
                    result.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                }
                else
                {
                    result.push_back(static_cast<char>(0xE0 | ((code >> 12) & 0x0F)));
                    result.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                    result.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                }
                break;
            }
            default:
                return false;
            }
        }
        else
        {
            result.push_back(c);
        }
    }
    return false;
}

bool parseJsonInt(const std::string &src, size_t &pos, int &value)
{
    skipWs(src, pos);
    size_t start = pos;
    if (pos < src.size() && (src[pos] == '-' || src[pos] == '+'))
    {
        ++pos;
    }
    size_t digitsStart = pos;
    while (pos < src.size() && std::isdigit(static_cast<unsigned char>(src[pos])))
    {
        ++pos;
    }
    if (pos == digitsStart)
        return false;
    try
    {
        value = std::stoi(src.substr(start, pos - start));
        return true;
    }
    catch (...)
    {
        return false;
    }
}

bool parseTasksJson(const std::string &src, std::vector<Task> &tasks)
{
    size_t pos = 0;
    skipWs(src, pos);
    if (pos == src.size())
    {
        tasks.clear();
        return true;
    }
    if (pos >= src.size() || src[pos] != '[')
        return false;
    ++pos;
    skipWs(src, pos);

    tasks.clear();
    if (pos < src.size() && src[pos] == ']')
    {
        ++pos;
        skipWs(src, pos);
        return pos == src.size();
    }

    while (pos < src.size())
    {
        skipWs(src, pos);
        if (pos >= src.size() || src[pos] != '{')
            return false;
        ++pos;

        Task t;
        skipWs(src, pos);
        if (pos < src.size() && src[pos] == '}')
        {
            ++pos;
            tasks.push_back(t);
        }
        else
        {
            while (pos < src.size())
            {
                std::string key;
                if (!parseJsonString(src, pos, key))
                    return false;
                skipWs(src, pos);
                if (pos >= src.size() || src[pos] != ':')
                    return false;
                ++pos;
                skipWs(src, pos);

                if (key == "id")
                {
                    if (!parseJsonInt(src, pos, t.id))
                        return false;
                }
                else if (key == "description")
                {
                    if (!parseJsonString(src, pos, t.description))
                        return false;
                }
                else if (key == "status")
                {
                    if (!parseJsonString(src, pos, t.status))
                        return false;
                }
                else if (key == "createdAt")
                {
                    if (!parseJsonString(src, pos, t.createdAt))
                        return false;
                }
                else if (key == "updatedAt")
                {
                    if (!parseJsonString(src, pos, t.updatedAt))
                        return false;
                }
                else
                {
                    std::string dummy;
                    if (pos < src.size() && src[pos] == '"')
                    {
                        if (!parseJsonString(src, pos, dummy))
                            return false;
                    }
                    else
                    {
                        while (pos < src.size() && src[pos] != ',' && src[pos] != '}')
                        {
                            ++pos;
                        }
                    }
                }

                skipWs(src, pos);
                if (pos < src.size() && src[pos] == ',')
                {
                    ++pos;
                    continue;
                }
                if (pos < src.size() && src[pos] == '}')
                {
                    ++pos;
                    break;
                }
                return false;
            }
            tasks.push_back(t);
        }

        skipWs(src, pos);
        if (pos < src.size() && src[pos] == ',')
        {
            ++pos;
            continue;
        }
        if (pos < src.size() && src[pos] == ']')
        {
            ++pos;
            break;
        }
        return false;
    }

    skipWs(src, pos);
    return pos == src.size();
}

bool fileExists(const std::string &path)
{
    std::ifstream f(path.c_str());
    return f.good();
}

std::vector<Task> loadTasks()
{
    if (!fileExists(kFileName))
    {
        std::vector<Task> empty;
        saveTasks(empty);
        return empty;
    }

    std::ifstream in(kFileName.c_str());
    if (!in)
    {
        std::cerr << "Error: Could not open " << kFileName << "\n";
        std::exit(1);
    }

    std::ostringstream ss;
    ss << in.rdbuf();
    std::string content = ss.str();

    std::vector<Task> tasks;
    if (!parseTasksJson(content, tasks))
    {
        std::cerr << "Error: " << kFileName << " contains invalid JSON.\n";
        std::exit(1);
    }
    return tasks;
}

int nextTaskId(const std::vector<Task> &tasks)
{
    int maxId = 0;
    for (size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].id > maxId)
        {
            maxId = tasks[i].id;
        }
    }
    return maxId + 1;
}

bool parseId(const std::string &raw, int &id)
{
    if (raw.empty())
        return false;
    for (size_t i = 0; i < raw.size(); ++i)
    {
        if (!std::isdigit(static_cast<unsigned char>(raw[i])))
            return false;
    }
    try
    {
        id = std::stoi(raw);
        return id > 0;
    }
    catch (...)
    {
        return false;
    }
}

void cmdAdd(const std::string &desc)
{
    std::string cleanDesc = trim(desc);
    if (cleanDesc.empty())
    {
        std::cerr << "Error: Task description cannot be empty.\n";
        std::exit(1);
    }

    std::vector<Task> tasks = loadTasks();
    std::string ts = nowTimestamp();

    Task t;
    t.id = nextTaskId(tasks);
    t.description = cleanDesc;
    t.status = "todo";
    t.createdAt = ts;
    t.updatedAt = ts;

    tasks.push_back(t);
    saveTasks(tasks);
    std::cout << "Task added successfully (ID: " << t.id << ")\n";
}

void cmdUpdate(const std::string &rawId, const std::string &desc)
{
    int id = 0;
    if (!parseId(rawId, id))
    {
        std::cerr << "Error: Invalid task ID '" << rawId << "'.\n";
        std::exit(1);
    }

    std::string cleanDesc = trim(desc);
    if (cleanDesc.empty())
    {
        std::cerr << "Error: Task description cannot be empty.\n";
        std::exit(1);
    }

    std::vector<Task> tasks = loadTasks();
    for (size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].id == id)
        {
            tasks[i].description = cleanDesc;
            tasks[i].updatedAt = nowTimestamp();
            saveTasks(tasks);
            std::cout << "Task updated successfully (ID: " << id << ")\n";
            return;
        }
    }

    std::cerr << "Error: Task with ID " << id << " not found.\n";
    std::exit(1);
}

void cmdDelete(const std::string &rawId)
{
    int id = 0;
    if (!parseId(rawId, id))
    {
        std::cerr << "Error: Invalid task ID '" << rawId << "'.\n";
        std::exit(1);
    }

    std::vector<Task> tasks = loadTasks();
    bool found = false;
    std::vector<Task> updated;
    for (size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].id == id)
        {
            found = true;
        }
        else
        {
            updated.push_back(tasks[i]);
        }
    }

    if (!found)
    {
        std::cerr << "Error: Task with ID " << id << " not found.\n";
        std::exit(1);
    }

    saveTasks(updated);
    std::cout << "Task deleted successfully (ID: " << id << ")\n";
}

void cmdSetStatus(const std::string &rawId, const std::string &newStatus)
{
    int id = 0;
    if (!parseId(rawId, id))
    {
        std::cerr << "Error: Invalid task ID '" << rawId << "'.\n";
        std::exit(1);
    }

    std::vector<Task> tasks = loadTasks();
    for (size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].id == id)
        {
            tasks[i].status = newStatus;
            tasks[i].updatedAt = nowTimestamp();
            saveTasks(tasks);
            std::cout << "Task marked as " << newStatus << " (ID: " << id << ")\n";
            return;
        }
    }

    std::cerr << "Error: Task with ID " << id << " not found.\n";
    std::exit(1);
}

void cmdList(const std::string &filter)
{
    if (!filter.empty() && filter != "todo" && filter != "in-progress" && filter != "done")
    {
        std::cerr << "Error: Invalid status filter '" << filter
                  << "'. Expected: todo, in-progress, or done.\n";
        std::exit(1);
    }

    std::vector<Task> tasks = loadTasks();
    bool any = false;

    for (size_t i = 0; i < tasks.size(); ++i)
    {
        const Task &t = tasks[i];
        if (filter.empty() || t.status == filter)
        {
            any = true;
            std::cout << "[" << t.id << "] (" << t.status << ") " << t.description
                      << " | Created: " << t.createdAt
                      << " | Updated: " << t.updatedAt << "\n";
        }
    }

    if (!any)
    {
        if (filter.empty())
        {
            std::cout << "No tasks found.\n";
        }
        else
        {
            std::cout << "No tasks with status '" << filter << "'.\n";
        }
    }
}

void printUsage()
{
    std::cout << "Usage:\n"
              << "  task-cli add \"<description>\"\n"
              << "  task-cli update <id> \"<description>\"\n"
              << "  task-cli delete <id>\n"
              << "  task-cli mark-in-progress <id>\n"
              << "  task-cli mark-done <id>\n"
              << "  task-cli list [todo|in-progress|done]\n";
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printUsage();
        return 1;
    }

    std::string cmd = argv[1];

    if (cmd == "add")
    {
        if (argc < 3)
        {
            std::cerr << "Error: Missing task description.\n";
            return 1;
        }
        if (argc > 3)
        {
            std::cerr << "Error: Too many arguments. Put multi-word descriptions in quotes.\n";
            return 1;
        }
        cmdAdd(argv[2]);
    }
    else if (cmd == "update")
    {
        if (argc < 4)
        {
            std::cerr << "Error: Missing ID or new description.\n";
            return 1;
        }
        if (argc > 4)
        {
            std::cerr << "Error: Too many arguments.\n";
            return 1;
        }
        cmdUpdate(argv[2], argv[3]);
    }
    else if (cmd == "delete")
    {
        if (argc < 3)
        {
            std::cerr << "Error: Missing task ID.\n";
            return 1;
        }
        if (argc > 3)
        {
            std::cerr << "Error: Too many arguments.\n";
            return 1;
        }
        cmdDelete(argv[2]);
    }
    else if (cmd == "mark-in-progress")
    {
        if (argc < 3)
        {
            std::cerr << "Error: Missing task ID.\n";
            return 1;
        }
        if (argc > 3)
        {
            std::cerr << "Error: Too many arguments.\n";
            return 1;
        }
        cmdSetStatus(argv[2], "in-progress");
    }
    else if (cmd == "mark-done")
    {
        if (argc < 3)
        {
            std::cerr << "Error: Missing task ID.\n";
            return 1;
        }
        if (argc > 3)
        {
            std::cerr << "Error: Too many arguments.\n";
            return 1;
        }
        cmdSetStatus(argv[2], "done");
    }
    else if (cmd == "list")
    {
        if (argc == 2)
        {
            cmdList("");
        }
        else if (argc == 3)
        {
            cmdList(argv[2]);
        }
        else
        {
            std::cerr << "Error: Too many arguments for list.\n";
            return 1;
        }
    }
    else
    {
        std::cerr << "Error: Unknown command '" << cmd << "'.\n";
        printUsage();
        return 1;
    }

    return 0;
}