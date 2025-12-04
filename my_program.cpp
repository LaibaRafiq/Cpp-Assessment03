#include <iostream>
#include <string>
#include <stdexcept>
#include <cctype>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <functional>
#include <map>
#include <queue>
#include <vector>
#include <limits>
#include <cstring>
#include <ctime>
using namespace std;

// Encryption key for XOR cipher
const string ENCRYPTION_KEY = "BookRental2024SecureKey!";

string encryptDecrypt(const string& data) {
    string result = data;
    for (size_t i = 0; i < result.length(); i++) {
        result[i] ^= ENCRYPTION_KEY[i % ENCRYPTION_KEY.length()];
    }
    return result;
}

bool isValidString(const string& str, int maxLen = 100) {
    if (str.empty() || str.length() > maxLen) return false;
    for (char c : str) {
        if (c == ',' || c == '\n' || c == '\r') return false;
    }
    return true;
}

bool isValidPrice(float price) {
    return price > 0 && price < 1000000;
}

string sanitizeInput(const string& input) {
    string sanitized = input;
    size_t pos = 0;
    while ((pos = sanitized.find_first_of(",\n\r", pos)) != string::npos) {
        sanitized.erase(pos, 1);
    }
    if (sanitized.length() > 100) sanitized = sanitized.substr(0, 100);
    return sanitized;
}


class Book {
private:
    string name;
    string author;
    string category;
    float rentPrice;
    int isRented; 

public:
    Book() {
        isRented = 0;
    }

    Book(string n, string a, string c, float price) {
        name = n;
        author = a;
        category = c;
        rentPrice = price;
        isRented = 0;
    }

 
    string getName() const { return name; }
    string getAuthor() const { return author; }
    string getCategory() const { return category; }
    float getRentPrice() const { return rentPrice; }
    int getIsRented() const { return isRented; }

    // Setters
    void setName(string n) { name = n; }
    void setAuthor(string a) { author = a; }
    void setCategory(string c) { category = c; }
    void setRentPrice(float price) { rentPrice = price; }
    void setIsRented(int status) { isRented = status; }
};

struct BookNode {
    Book data;
    BookNode* next;
    BookNode(Book b) : data(b), next(nullptr) {}
};

class BookManager {
private:
    BookNode* head;
    map<string, BookNode*> nameMap;
    queue<string> recentTransactions;
    int count;

public:
    BookManager() : head(nullptr), count(0) {}
    
    void addBook(Book book) {
        BookNode* newNode = new BookNode(book);
        newNode->next = head;
        head = newNode;
        nameMap[book.getName()] = newNode;
        count++;
    }
    
    int getCount() const { return count; }
    
    BookNode* getHead() { return head; }
    
    BookNode* findByName(const string& name) {
        if (nameMap.find(name) != nameMap.end()) {
            return nameMap[name];
        }
        return nullptr;
    }
    
    void addTransaction(const string& transaction) {
        recentTransactions.push(transaction);
        if (recentTransactions.size() > 10) {
            recentTransactions.pop();
        }
        saveTransactionToFile(transaction);
    }
    
    void saveTransactionToFile(const string& transaction) {
        try {
            ofstream file("transaction_history.txt", ios::app | ios::binary);
            if (!file.is_open()) return;
            string timestamp = getCurrentTimestamp();
            string data = timestamp + " | " + transaction + "\n";
            string encrypted = encryptDecrypt(data);
            file.write(encrypted.c_str(), encrypted.length());
            file.close();
        } catch (...) {
            // Silent fail for transaction logging
        }
    }
    
    string getCurrentTimestamp() {
        time_t now = time(0);
        char dt[100];
        strftime(dt, sizeof(dt), "%Y-%m-%d %H:%M:%S", localtime(&now));
        return string(dt);
    }
    
    void showRecentTransactions() {
        if (recentTransactions.empty()) {
            cout << "No recent transactions.\n";
            return;
        }
        queue<string> temp = recentTransactions;
        cout << "\n--- Recent Transactions (Last 10) ---\n";
        int i = 1;
        while (!temp.empty()) {
            cout << i++ << ". " << temp.front() << endl;
            temp.pop();
        }
    }
    
    void showAllTransactions() {
        try {
            ifstream file("transaction_history.txt", ios::binary);
            if (!file.is_open()) {
                cout << "No transaction history found.\n";
                return;
            }
            string encryptedData((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
            file.close();
            
            if (encryptedData.empty()) {
                cout << "No transaction history found.\n";
                return;
            }
            
            string decrypted = encryptDecrypt(encryptedData);
            istringstream stream(decrypted);
            string line;
            vector<string> transactions;
            
            while (getline(stream, line)) {
                if (!line.empty()) {
                    transactions.push_back(line);
                }
            }
            
            if (transactions.empty()) {
                cout << "No transaction history found.\n";
                return;
            }
            
            cout << "\n--- ALL Transaction History (" << transactions.size() << " transactions) ---\n";
            for (size_t i = 0; i < transactions.size(); i++) {
                cout << i + 1 << ". " << transactions[i] << endl;
            }
        } catch (const exception& e) {
            cout << "Error loading transaction history: " << e.what() << "\n";
        } catch (...) {
            cout << "Unknown error loading transaction history.\n";
        }
    }
    
    bool updateBookName(const string& oldName, const string& newName) {
        if (nameMap.find(oldName) == nameMap.end()) return false;
        BookNode* node = nameMap[oldName];
        nameMap.erase(oldName);
        nameMap[newName] = node;
        return true;
    }
    
    bool deleteBook(const string& name) {
        if (nameMap.find(name) == nameMap.end()) return false;
        
        BookNode* toDelete = nameMap[name];
        if (toDelete == head) {
            head = head->next;
        } else {
            BookNode* current = head;
            while (current && current->next != toDelete) {
                current = current->next;
            }
            if (current) current->next = toDelete->next;
        }
        nameMap.erase(name);
        delete toDelete;
        count--;
        return true;
    }
    
    void clear() {
        while (head) {
            BookNode* temp = head;
            head = head->next;
            delete temp;
        }
        nameMap.clear();
        count = 0;
    }
    
    ~BookManager() { clear(); }
};

class User {
private:
    string username;
    string hashedPassword;
    string role;

public:
    User() {}
    User(string u, string pwd, string r) : username(u), role(r) {
        hashedPassword = hashPassword(pwd);
    }
    
    string getUsername() const { return username; }
    string getHashedPassword() const { return hashedPassword; }
    string getRole() const { return role; }
    
    void setUsername(string u) { username = u; }
    void setHashedPassword(string h) { hashedPassword = h; }
    void setRole(string r) { role = r; }
    
    static string hashPassword(const string& password) {
        hash<string> hasher;
        size_t h1 = hasher(password + "salt1");
        size_t h2 = hasher(password + "salt2");
        ostringstream oss;
        oss << hex << setfill('0') << setw(16) << h1 << setw(16) << h2;
        return oss.str();
    }
};


float getValidatedFloat() {
    float value;
    while (true) {
        try {
            cin >> value;
            if (cin.fail()) throw runtime_error("Invalid number!");
            return value;
        } catch (...) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid input! Enter a valid amount: ";
        }
    }
}

int getValidatedChoice(int min, int max) {
    int choice;
    while (true) {
        try {
            cin >> choice;
            if (cin.fail()) throw runtime_error("Invalid choice!");
            if (choice < min || choice > max)
                throw runtime_error("Out of range!");
            return choice;
        } catch (...) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Enter a valid choice (" << min << "-" << max << "): ";
        }
    }
}


void bubbleSortByPrice(BookManager& manager) {
    BookNode* current = manager.getHead();
    vector<Book> books;
    while (current) {
        books.push_back(current->data);
        current = current->next;
    }
    for (size_t i = 0; i < books.size() - 1; i++)
        for (size_t j = 0; j < books.size() - i - 1; j++)
            if (books[j].getRentPrice() > books[j + 1].getRentPrice())
                swap(books[j], books[j + 1]);
    
    manager.clear();
    for (auto& book : books) {
        manager.addBook(book);
    }
}

void linearSearchCategory(BookManager& manager, string key) {
    bool found = false;
    BookNode* current = manager.getHead();
    while (current) {
        if (current->data.getCategory() == key) {
            cout << "\nMatch Found:\n";
            cout << "Name: " << current->data.getName() << endl;
            cout << "Author: " << current->data.getAuthor() << endl;
            cout << "Category: " << current->data.getCategory() << endl;
            cout << "Rent Price: " << current->data.getRentPrice() << endl;
            if (current->data.getIsRented() == 1) cout << "Status: Rented\n";
            else cout << "Status: Available\n";
            found = true;
        }
        current = current->next;
    }
    if (!found) cout << "No book found under this category.\n";
}

BookNode* searchByName(BookManager& manager, string key) {
    return manager.findByName(key);
}

void saveTransactions(BookManager& manager) {
    try {
        ofstream file("transactions.txt", ios::binary);
        if (!file.is_open()) {
            throw runtime_error("Cannot open file for writing");
        }
        BookNode* current = manager.getHead();
        while (current) {
            if (file.fail() || file.bad()) {
                throw runtime_error("File write operation failed");
            }
            string data = current->data.getName() + "," +
                         current->data.getAuthor() + "," +
                         current->data.getCategory() + "," +
                         to_string(current->data.getRentPrice()) + "," +
                         to_string(current->data.getIsRented()) + "\n";
            string encrypted = encryptDecrypt(data);
            file.write(encrypted.c_str(), encrypted.length());
            if (file.fail()) {
                throw runtime_error("File write operation failed");
            }
            current = current->next;
        }
        file.close();
        if (file.fail()) {
            throw runtime_error("File close operation failed");
        }
    } catch (const exception& e) {
        cout << "Error saving transactions: " << e.what() << "\n";
    } catch (...) {
        cout << "Unknown error occurred while saving transactions.\n";
    }
}

void loadTransactions(BookManager& manager) {
    try {
        ifstream file("transactions.txt", ios::binary);
        if (!file.is_open()) {
            return;
        }
        string encryptedData((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        file.close();
        
        if (encryptedData.empty()) return;
        
        string decrypted = encryptDecrypt(encryptedData);
        istringstream stream(decrypted);
        string line;
        
        while (getline(stream, line)) {
            if (line.empty()) continue;
            string tokens[5];
            int tokenIdx = 0;
            size_t start = 0;
            for (size_t i = 0; i < line.length() && tokenIdx < 5; i++) {
                if (line[i] == ',') {
                    tokens[tokenIdx] = line.substr(start, i - start);
                    start = i + 1;
                    tokenIdx++;
                }
            }
            if (tokenIdx == 4 && start < line.length()) {
                tokens[4] = line.substr(start);
            }
            if (tokenIdx >= 4) {
                try {
                    if (!isValidString(tokens[0]) || !isValidString(tokens[1]) || !isValidString(tokens[2])) {
                        continue;
                    }
                    float price = stof(tokens[3]);
                    if (!isValidPrice(price)) continue;
                    int rented = stoi(tokens[4]);
                    if (rented != 0 && rented != 1) continue;
                    
                    Book book(sanitizeInput(tokens[0]), sanitizeInput(tokens[1]), sanitizeInput(tokens[2]), price);
                    book.setIsRented(rented);
                    manager.addBook(book);
                } catch (const invalid_argument& e) {
                    continue;
                } catch (const out_of_range& e) {
                    continue;
                } catch (...) {
                    continue;
                }
            }
        }
    } catch (const exception& e) {
        cout << "Error loading transactions: " << e.what() << "\n";
    } catch (...) {
        cout << "Unknown error occurred while loading transactions.\n";
    }
}

void saveUsers(User arr[], int size) {
    try {
        ofstream file("users.txt", ios::binary);
        if (!file.is_open()) throw runtime_error("Cannot open file for writing");
        for (int i = 0; i < size; i++) {
            if (file.fail() || file.bad()) throw runtime_error("File write operation failed");
            string data = arr[i].getUsername() + "," +
                         arr[i].getHashedPassword() + "," +
                         arr[i].getRole() + "\n";
            string encrypted = encryptDecrypt(data);
            file.write(encrypted.c_str(), encrypted.length());
            if (file.fail()) throw runtime_error("File write operation failed");
        }
        file.close();
        if (file.fail()) throw runtime_error("File close operation failed");
    } catch (const exception& e) {
        cout << "Error saving users: " << e.what() << "\n";
    } catch (...) {
        cout << "Unknown error occurred while saving users.\n";
    }
}

int loadUsers(User arr[]) {
    try {
        ifstream file("users.txt", ios::binary);
        if (!file.is_open()) return 0;
        string encryptedData((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        file.close();
        
        if (encryptedData.empty()) return 0;
        
        string decrypted = encryptDecrypt(encryptedData);
        istringstream stream(decrypted);
        string line;
        int count = 0;
        
        while (getline(stream, line) && count < 100) {
            if (line.empty()) continue;
            string tokens[3];
            int idx = 0;
            size_t start = 0;
            for (size_t i = 0; i < line.length() && idx < 3; i++) {
                if (line[i] == ',') {
                    tokens[idx++] = line.substr(start, i - start);
                    start = i + 1;
                }
            }
            if (idx == 2) tokens[2] = line.substr(start);
            if (idx >= 2) {
                if (!isValidString(tokens[0]) || !isValidString(tokens[1]) || 
                    (tokens[2] != "admin" && tokens[2] != "user")) {
                    continue;
                }
                arr[count].setUsername(sanitizeInput(tokens[0]));
                arr[count].setHashedPassword(tokens[1]);
                arr[count].setRole(tokens[2]);
                count++;
            }
        }
        return count;
    } catch (const exception& e) {
        cout << "Error loading users: " << e.what() << "\n";
        return 0;
    } catch (...) {
        cout << "Unknown error occurred while loading users.\n";
        return 0;
    }
}

User* loginUser(User users[], int userCount) {
    try {
        cin.ignore();
        string username, password;
        cout << "Enter username: ";
        getline(cin, username);
        if (!isValidString(username, 50)) {
            cout << "Invalid username format!\n";
            return nullptr;
        }
        username = sanitizeInput(username);
        
        cout << "Enter password: ";
        getline(cin, password);
        if (!isValidString(password, 100)) {
            cout << "Invalid password format!\n";
            return nullptr;
        }
        
        string hashedPwd = User::hashPassword(password);
        for (int i = 0; i < userCount; i++) {
            if (users[i].getUsername() == username && users[i].getHashedPassword() == hashedPwd) {
                cout << "Login successful! Role: " << users[i].getRole() << "\n";
                return &users[i];
            }
        }
        cout << "Invalid username or password!\n";
        return nullptr;
    } catch (const exception& e) {
        cout << "Login error: " << e.what() << "\n";
        return nullptr;
    } catch (...) {
        cout << "Unknown error during login.\n";
        return nullptr;
    }
}

bool registerUser(User users[], int& userCount) {
    try {
        cin.ignore();
        string username, password, role;
        cout << "Enter username: ";
        getline(cin, username);
        if (!isValidString(username, 50)) {
            cout << "Invalid username format! (Max 50 characters, no commas/newlines)\n";
            return false;
        }
        username = sanitizeInput(username);
        
        for (int i = 0; i < userCount; i++) {
            if (users[i].getUsername() == username) {
                cout << "Username already exists!\n";
                return false;
            }
        }
        
        cout << "Enter password: ";
        getline(cin, password);
        if (!isValidString(password, 100) || password.length() < 3) {
            cout << "Invalid password! (Min 3 characters, Max 100, no commas/newlines)\n";
            return false;
        }
        
        cout << "Enter role (admin/user): ";
        getline(cin, role);
        if (role != "admin" && role != "user") role = "user";
        
        users[userCount] = User(username, password, role);
        userCount++;
        saveUsers(users, userCount);
        cout << "User registered successfully!\n";
        return true;
    } catch (const exception& e) {
        cout << "Registration error: " << e.what() << "\n";
        return false;
    } catch (...) {
        cout << "Unknown error during registration.\n";
        return false;
    }
}

int main() {
    BookManager bookManager;
    User users[100];
    int userCount = 0;
    User* currentUser = nullptr;
    int choice, option;
    
    loadTransactions(bookManager);
    userCount = loadUsers(users);
    
    cout << "\n====== AUTHENTICATION ======\n";
    cout << "1 - Login\n2 - Register\nEnter choice: ";
    int authChoice = getValidatedChoice(1, 2);
    
    if (authChoice == 1) {
        currentUser = loginUser(users, userCount);
        if (!currentUser) {
            cout << "Login failed. Exiting...\n";
            return 0;
        }
    } else {
        if (!registerUser(users, userCount)) {
            cout << "Registration failed. Exiting...\n";
            return 0;
        }
        currentUser = &users[userCount - 1];
    }

    do {
        try {
            cout << "\n====== BOOK RENTAL MANAGEMENT SYSTEM ======\n";
            cout << "1 - Add Book to Store\n";
            cout << "2 - Rent a Book\n";
            cout << "3 - Reports\n";
            cout << "4 - Update or Delete Record\n";
            cout << "5 - Exit\n";
            cout << "Enter your choice: ";
            if (!(cin >> choice)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid input! Please enter a number.\n";
                continue;
            }

        switch(choice) {
            case 1: {
                try {
                    cin.ignore();
                    string name, author, category;
                    float rentPrice;

                    cout << "Enter book name: ";
                    getline(cin, name);
                    if (!isValidString(name)) {
                        cout << "Invalid book name! (Max 100 characters, no commas/newlines)\n";
                        break;
                    }
                    name = sanitizeInput(name);

                    cout << "Enter author: ";
                    getline(cin, author);
                    if (!isValidString(author)) {
                        cout << "Invalid author name! (Max 100 characters, no commas/newlines)\n";
                        break;
                    }
                    author = sanitizeInput(author);

                    cout << "Enter category: ";
                    getline(cin, category);
                    if (!isValidString(category)) {
                        cout << "Invalid category! (Max 100 characters, no commas/newlines)\n";
                        break;
                    }
                    category = sanitizeInput(category);

                    cout << "Enter rent price: ";
                    rentPrice = getValidatedFloat();
                    if (!isValidPrice(rentPrice)) {
                        cout << "Invalid price! (Must be between 0 and 1,000,000)\n";
                        break;
                    }

                    Book newBook(name, author, category, rentPrice);
                    newBook.setIsRented(0);
                    bookManager.addBook(newBook);
                    bookManager.addTransaction(name + " (Added)");
                    saveTransactions(bookManager);
                    cout << "Book added successfully!\n";
                } catch (const exception& e) {
                    cout << "Error adding book: " << e.what() << "\n";
                } catch (...) {
                    cout << "Unknown error occurred.\n";
                }
                break;
            }

            case 2: {
                if (bookManager.getCount() == 0) {
                    cout << "No books available to rent!\n";
                    break;
                }

                cout << "\n--- Available Books ---\n";
                bool hasAvailable = false;
                int index = 1;
                vector<BookNode*> availableBooks;
                BookNode* current = bookManager.getHead();
                while (current) {
                    if (current->data.getIsRented() == 0) {
                        cout << "[" << index++ << "] " << current->data.getName() 
                             << " by " << current->data.getAuthor() 
                             << " - Rs. " << current->data.getRentPrice() << endl;
                        availableBooks.push_back(current);
                        hasAvailable = true;
                    }
                    current = current->next;
                }

                if (!hasAvailable) {
                    cout << "No books available to rent!\n";
                    break;
                }

                try {
                    int rentChoice;
                    cout << "Enter book number to rent: ";
                    if (!(cin >> rentChoice)) {
                        cin.clear();
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                        cout << "Invalid input! Please enter a number.\n";
                        break;
                    }

                    if (rentChoice < 1 || rentChoice > (int)availableBooks.size()) {
                        cout << "Invalid selection!\n";
                    } else {
                        BookNode* selected = availableBooks[rentChoice - 1];
                        if (!selected) {
                            cout << "Error: Book not found!\n";
                            break;
                        }
                        selected->data.setIsRented(1);
                        bookManager.addTransaction(selected->data.getName() + " (Rented)");
                        saveTransactions(bookManager);
                        cout << "Book rented successfully. Rent cost: Rs. " 
                             << selected->data.getRentPrice() << endl;
                    }
                } catch (const exception& e) {
                    cout << "Error renting book: " << e.what() << "\n";
                } catch (...) {
                    cout << "Unknown error occurred.\n";
                }
                break;
            }

            case 3: {
                do {
                    cout << "\n--- REPORT MENU ---\n";
                    cout << "1 - View All Books\n";
                    cout << "2 - View Rented Books\n";
                    cout << "3 - Inventory Status\n";
                    cout << "4 - Sort Books\n";
                    cout << "5 - Search Books\n";
                    cout << "6 - Back to Main Menu\n";
                    cout << "Enter your choice: ";
                    cin >> option;

                    if (option == 1) {
                        if (bookManager.getCount() == 0) {
                            cout << "No books in store.\n";
                        } else {
                            cout << "\nAll Books in Store:\n";
                            int index = 1;
                            BookNode* current = bookManager.getHead();
                            while (current) {
                                cout << "[" << index++ << "] " << current->data.getName() 
                                     << " by " << current->data.getAuthor();
                                if (current->data.getIsRented() == 1) cout << " (Rented)";
                                cout << endl;
                                current = current->next;
                            }
                        }
                    } 
                    else if (option == 2) {
                        cout << "\nRented Books:\n";
                        bool found = false;
                        int index = 1;
                        BookNode* current = bookManager.getHead();
                        while (current) {
                            if (current->data.getIsRented() == 1) {
                                cout << "[" << index++ << "] " << current->data.getName() 
                                     << " by " << current->data.getAuthor() 
                                     << " - Rs. " << current->data.getRentPrice() << endl;
                                found = true;
                            }
                            current = current->next;
                        }
                        if (!found) cout << "No books currently rented.\n";
                    } 
                    else if (option == 3) {
                        cout << "\n--- Inventory Status ---\n";
                        int total = bookManager.getCount();
                        int rentedCount = 0;
                        BookNode* current = bookManager.getHead();
                        while (current) {
                            if (current->data.getIsRented() == 1) rentedCount++;
                            current = current->next;
                        }
                        cout << "Total Books: " << total << endl;
                        cout << "Books Available: " << total - rentedCount << endl;
                        cout << "Books Rented: " << rentedCount << endl;
                    }
                    else if (option == 4) {
                        if (bookManager.getCount() == 0) {
                            cout << "No books to sort!\n";
                        } else {
                            bubbleSortByPrice(bookManager);
                            cout << "Books sorted by price successfully!\n";
                        }
                    }
                    else if (option == 5) {
                        if (bookManager.getCount() == 0) {
                            cout << "No books available to search!\n";
                        } else {
                            cout << "1 - Search by Category (Linear Search)\n";
                            cout << "2 - Search by Name (Map Lookup - O(1))\n";
                            cout << "7 - View Recent Transactions (Last 10)\n";
                            cout << "8 - View ALL Transaction History\n";
                            int s = getValidatedChoice(1, 8);
                            
                            cin.ignore();
                            try {
                                if (s == 1) {
                                    string key;
                                    cout << "Enter category to search: ";
                                    getline(cin, key);
                                    if (!isValidString(key)) {
                                        cout << "Invalid category format!\n";
                                    } else {
                                        linearSearchCategory(bookManager, sanitizeInput(key));
                                    }
                                } else if (s == 2) {
                                    string key;
                                    cout << "Enter book name to search: ";
                                    getline(cin, key);
                                    if (!isValidString(key)) {
                                        cout << "Invalid book name format!\n";
                                    } else {
                                        BookNode* found = searchByName(bookManager, sanitizeInput(key));
                                        
                                        if (found) {
                                            cout << "\nBook found:\n";
                                            cout << "Name: " << found->data.getName() << endl;
                                            cout << "Author: " << found->data.getAuthor() << endl;
                                            cout << "Category: " << found->data.getCategory() << endl;
                                            cout << "Rent Price: " << found->data.getRentPrice() << endl;
                                            if (found->data.getIsRented() == 1) cout << "Status: Rented\n";
                                            else cout << "Status: Available\n";
                                        } else {
                                            cout << "No book found with that name.\n";
                                        }
                                    }
                                } else if (s == 7) {
                                    bookManager.showRecentTransactions();
                                } else if (s == 8) {
                                    bookManager.showAllTransactions();
                                }
                            } catch (const exception& e) {
                                cout << "Search error: " << e.what() << "\n";
                            } catch (...) {
                                cout << "Unknown error during search.\n";
                            }
                        }
                    }

                } while (option != 6);
                break;
            }

            case 4: {
                int subChoice;
                cout << "\n1 - Update Book Name\n";
                cout << "2 - Delete Book\n";
                cout << "Enter choice: ";
                cin >> subChoice;

                if (subChoice == 1) {
                    try {
                        if (bookManager.getCount() == 0) {
                            cout << "No books to update!\n";
                        } else {
                            cin.ignore();
                            string bookName;
                            cout << "Enter book name to update: ";
                            getline(cin, bookName);
                            if (!isValidString(bookName)) {
                                cout << "Invalid book name format!\n";
                            } else {
                                bookName = sanitizeInput(bookName);
                                BookNode* found = bookManager.findByName(bookName);
                                if (!found) {
                                    cout << "Book not found!\n";
                                } else {
                                    string newName;
                                    cout << "Enter new book name: ";
                                    getline(cin, newName);
                                    if (!isValidString(newName)) {
                                        cout << "Invalid new book name format!\n";
                                    } else {
                                        newName = sanitizeInput(newName);
                                        if (bookManager.updateBookName(bookName, newName)) {
                                            found->data.setName(newName);
                                            bookManager.addTransaction(bookName + " -> " + newName + " (Updated)");
                                            saveTransactions(bookManager);
                                            cout << "Book updated successfully!\n";
                                        } else {
                                            cout << "Update failed!\n";
                                        }
                                    }
                                }
                            }
                        }
                    } catch (const exception& e) {
                        cout << "Update error: " << e.what() << "\n";
                    } catch (...) {
                        cout << "Unknown error during update.\n";
                    }
                } 
                else if (subChoice == 2) {
                    try {
                        if (!currentUser || currentUser->getRole() != "admin") {
                            cout << "Access denied! Only admins can delete books.\n";
                        } else if (bookManager.getCount() == 0) {
                            cout << "No books to delete!\n";
                        } else {
                            cin.ignore();
                            string bookName;
                            cout << "Enter book name to delete: ";
                            getline(cin, bookName);
                            if (!isValidString(bookName)) {
                                cout << "Invalid book name format!\n";
                            } else {
                                bookName = sanitizeInput(bookName);
                                if (bookManager.deleteBook(bookName)) {
                                    bookManager.addTransaction(bookName + " (Deleted)");
                                    saveTransactions(bookManager);
                                    cout << "Book deleted successfully!\n";
                                } else {
                                    cout << "Book not found!\n";
                                }
                            }
                        }
                    } catch (const exception& e) {
                        cout << "Delete error: " << e.what() << "\n";
                    } catch (...) {
                        cout << "Unknown error during delete.\n";
                    }
                }
                break;
            }

            case 5:
                saveTransactions(bookManager);
                cout << "Exiting system... Goodbye!\n";
                break;

            default:
                cout << "Invalid selection. Try again.\n";
        }
        } catch (const exception& e) {
            cout << "System error: " << e.what() << "\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        } catch (...) {
            cout << "Unknown system error occurred.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }

    } while(choice != 5);

    return 0;
}
