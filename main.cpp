/*
 * Dynamic Memory Directory Explorer
 * Author: Prateek Yadav
 * GitHub: github.com/prateekyadav786
 *
 * Description:
 *   CLI file-system utility using custom Singly Linked List
 *   for runtime directory record storage with explicit memory
 *   management and recursive path traversal.
 *
 * Compile (Termux):
 *   g++ -o dir_explorer project1_directory_explorer.cpp
 *
 * Run:
 *   ./dir_explorer
 */

#include <iostream>
#include <string>
#include <dirent.h>
#include <sys/stat.h>
#include <cstring>
#include <algorithm>

using namespace std;

// ─────────────────────────────────────────────
// Node structure for Singly Linked List
// ─────────────────────────────────────────────
struct DirNode {
    string path;       // Full path of directory/file
    string name;       // Name of entry
    bool   isDir;      // true = directory, false = file
    long   size;       // File size in bytes (0 for dirs)
    DirNode* next;

    DirNode(const string& p, const string& n, bool d, long s)
        : path(p), name(n), isDir(d), size(s), next(nullptr) {}
};

// ─────────────────────────────────────────────
// Singly Linked List for directory records
// ─────────────────────────────────────────────
class DirectoryList {
private:
    DirNode* head;
    DirNode* tail;
    int      count;

public:
    DirectoryList() : head(nullptr), tail(nullptr), count(0) {}

    // O(1) insertion at tail
    void insert(const string& path, const string& name, bool isDir, long size) {
        DirNode* newNode = new DirNode(path, name, isDir, size);
        if (tail == nullptr) {
            head = tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
        }
        count++;
    }

    // Display all records
    void display() const {
        if (head == nullptr) {
            cout << "  [Empty — no records found]\n";
            return;
        }
        DirNode* current = head;
        int idx = 1;
        while (current != nullptr) {
            string type = current->isDir ? "[DIR] " : "[FILE]";
            cout << "  " << idx++ << ". " << type << " " << current->name;
            if (!current->isDir) {
                cout << "  (" << current->size << " bytes)";
            }
            cout << "\n";
            current = current->next;
        }
        cout << "\n  Total entries: " << count << "\n";
    }

    // Search by name
    DirNode* search(const string& name) const {
        DirNode* current = head;
        while (current != nullptr) {
            if (current->name == name) return current;
            current = current->next;
        }
        return nullptr;
    }

    // Count entries
    int getCount() const { return count; }

    // Explicit memory deallocation — no leaks
    void clear() {
        DirNode* current = head;
        while (current != nullptr) {
            DirNode* temp = current;
            current = current->next;
            delete temp;  // Free each node
        }
        head = tail = nullptr;
        count = 0;
    }

    // Destructor calls clear()
    ~DirectoryList() {
        clear();
    }
};

// ─────────────────────────────────────────────
// Input validation
// ─────────────────────────────────────────────
bool isValidPath(const string& path) {
    if (path.empty()) return false;
    if (path.length() > 4096) return false;  // PATH_MAX safety
    // Reject null bytes in path
    if (path.find('\0') != string::npos) return false;
    return true;
}

// ─────────────────────────────────────────────
// Recursive directory traversal
// ─────────────────────────────────────────────
void traverseDirectory(const string& basePath, DirectoryList& list,
                        int depth = 0, int maxDepth = 10) {
    // Depth limit — prevents infinite loops on symlinks
    if (depth > maxDepth) {
        cout << string(depth * 2, ' ')
             << "[MAX DEPTH REACHED: " << basePath << "]\n";
        return;
    }

    DIR* dir = opendir(basePath.c_str());
    if (dir == nullptr) {
        cerr << "  [Access denied or invalid path: " << basePath << "]\n";
        return;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        string name = entry->d_name;

        // Skip hidden entries and navigation entries
        if (name == "." || name == "..") continue;

        string fullPath = basePath + "/" + name;
        struct stat fileStat;

        if (stat(fullPath.c_str(), &fileStat) != 0) continue;

        bool isDir = S_ISDIR(fileStat.st_mode);
        long size  = isDir ? 0 : (long)fileStat.st_size;

        // Print with indentation showing depth
        cout << string(depth * 2, ' ') << (isDir ? "[+] " : "    ") << name;
        if (!isDir) cout << "  (" << size << " bytes)";
        cout << "\n";

        // Insert into linked list — O(1)
        list.insert(fullPath, name, isDir, size);

        // Recurse into subdirectories
        if (isDir) {
            traverseDirectory(fullPath, list, depth + 1, maxDepth);
        }
    }

    closedir(dir);
}

// ─────────────────────────────────────────────
// Menu
// ─────────────────────────────────────────────
void printMenu() {
    cout << "\n╔══════════════════════════════════════╗\n";
    cout << "║   Dynamic Memory Directory Explorer  ║\n";
    cout << "║   Author: Prateek Yadav              ║\n";
    cout << "╚══════════════════════════════════════╝\n";
    cout << "\n  1. Explore a directory\n";
    cout << "  2. View all stored records\n";
    cout << "  3. Search for a file/folder\n";
    cout << "  4. Clear records (free memory)\n";
    cout << "  5. Exit\n";
    cout << "\n  Choice: ";
}

int main() {
    DirectoryList list;
    int choice;
    string path, searchName;

    cout << "\n  Welcome to Dynamic Memory Directory Explorer\n";

    while (true) {
        printMenu();

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "  [Invalid input. Enter a number.]\n";
            continue;
        }
        cin.ignore(1000, '\n');

        switch (choice) {

            case 1: {
                cout << "\n  Enter directory path (e.g. /sdcard or /data/data): ";
                getline(cin, path);

                // Trim whitespace
                path.erase(0, path.find_first_not_of(" \t\r\n"));
                path.erase(path.find_last_not_of(" \t\r\n") + 1);

                if (!isValidPath(path)) {
                    cout << "  [Invalid path entered.]\n";
                    break;
                }

                // Clear old records before new traversal
                list.clear();
                cout << "\n  Traversing: " << path << "\n";
                cout << "  ─────────────────────────────\n";
                traverseDirectory(path, list);
                cout << "  ─────────────────────────────\n";
                cout << "  Traversal complete. " << list.getCount()
                     << " entries stored in memory.\n";
                break;
            }

            case 2: {
                cout << "\n  ── Stored Directory Records ──\n";
                list.display();
                break;
            }

            case 3: {
                if (list.getCount() == 0) {
                    cout << "  [No records. Explore a directory first.]\n";
                    break;
                }
                cout << "\n  Enter name to search: ";
                getline(cin, searchName);

                DirNode* result = list.search(searchName);
                if (result != nullptr) {
                    cout << "\n  ✓ Found!\n";
                    cout << "  Name : " << result->name << "\n";
                    cout << "  Path : " << result->path << "\n";
                    cout << "  Type : " << (result->isDir ? "Directory" : "File") << "\n";
                    if (!result->isDir)
                        cout << "  Size : " << result->size << " bytes\n";
                } else {
                    cout << "  ✗ Not found: " << searchName << "\n";
                }
                break;
            }

            case 4: {
                list.clear();
                cout << "  [All records cleared. Memory freed.]\n";
                break;
            }

            case 5: {
                cout << "\n  Exiting. Memory freed automatically.\n\n";
                return 0;
            }

            default:
                cout << "  [Invalid choice. Enter 1–5.]\n";
        }
    }

    return 0;
}
