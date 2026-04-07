/*
Project Title: Inventory Management – “Shop Stock Controller”
Student Name: M.YASHILA
Register No: 25BCE5171
*/
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <ctime>
#include <algorithm>
#include <limits>

using namespace std;

// ─────────────────────────────────────────────────────────────
//  UTILITY FUNCTIONS
// ─────────────────────────────────────────────────────────────

string getCurrentDate() {
    time_t t = time(nullptr);
    tm* now = localtime(&t);
    char buf[20];
    strftime(buf, sizeof(buf), "%d/%m/%Y", now);
    return string(buf);
}

string getCurrentTime() {
    time_t t = time(nullptr);
    tm* now = localtime(&t);
    char buf[20];
    strftime(buf, sizeof(buf), "%H:%M:%S", now);
    return string(buf);
}

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void printLine(char ch = '-', int len = 70) {
    cout << string(len, ch) << "\n";
}

// ═════════════════════════════════════════════════════════════
//  CLASS 1: Product
//  Stores info about a single product
// ═════════════════════════════════════════════════════════════

class Product {
private:
    string productID;
    string name;
    string category;
    double costPerUnit;
    int    reorderLevel;
    int    stockLevel;

public:
    // ── Constructors ──────────────────────────────────────────
    Product() : costPerUnit(0.0), reorderLevel(0), stockLevel(0) {}

    Product(string id, string nm, string cat,
            double cost, int reorder, int stock)
        : productID(id), name(nm), category(cat),
          costPerUnit(cost), reorderLevel(reorder), stockLevel(stock) {}

    // ── Getters ───────────────────────────────────────────────
    string getProductID()    const { return productID;    }
    string getName()         const { return name;         }
    string getCategory()     const { return category;     }
    double getCostPerUnit()  const { return costPerUnit;  }
    int    getReorderLevel() const { return reorderLevel; }
    int    getStockLevel()   const { return stockLevel;   }

    // ── Setters ───────────────────────────────────────────────
    void setStockLevel(int s)    { stockLevel   = s; }
    void setCostPerUnit(double c){ costPerUnit   = c; }
    void setReorderLevel(int r)  { reorderLevel  = r; }
    void setCategory(string c)   { category     = c; }
    void setName(string n)       { name         = n; }

    // ── Helpers ───────────────────────────────────────────────
    double getAmount()      const { return costPerUnit * stockLevel; }
    bool   isBelowReorder() const { return stockLevel < reorderLevel; }

    // ── Display one product row ───────────────────────────────
    void displayRow() const {
        string dispName = name;
        if (!dispName.empty()) dispName[0] = toupper(dispName[0]);
        string dispCat = category;
        if (!dispCat.empty()) dispCat[0] = toupper(dispCat[0]);
        cout << left
             << setw(10) << productID
             << setw(20) << dispName
             << setw(15) << dispCat
             << setw(12) << fixed << setprecision(2) << costPerUnit
             << setw(10) << reorderLevel
             << setw(10) << stockLevel
             << setw(12) << fixed << setprecision(2) << getAmount();
        if (isBelowReorder())
            cout << "  *** LOW STOCK ***";
        cout << "\n";
    }

    // ── Convert to CSV line ───────────────────────────────────
    string toCSV() const {
        ostringstream oss;
        oss << productID << ","
            << name      << ","
            << category  << ","
            << fixed << setprecision(2) << costPerUnit << ","
            << reorderLevel << ","
            << stockLevel;
        return oss.str();
    }

    // ── Build Product from CSV line ───────────────────────────
    static Product fromCSV(const string& line) {
        stringstream ss(line);
        string id, nm, cat, cost, reorder, stock;
        getline(ss, id,      ',');
        getline(ss, nm,      ',');
        getline(ss, cat,     ',');
        getline(ss, cost,    ',');
        getline(ss, reorder, ',');
        getline(ss, stock,   ',');
        return Product(id, nm, cat,
                       stod(cost), stoi(reorder), stoi(stock));
    }
};

// ═════════════════════════════════════════════════════════════
//  CLASS 2: Transaction
//  Stores one purchase or sell record
// ═════════════════════════════════════════════════════════════

class Transaction {
private:
    string transactionID;
    string date;
    string productID;
    int    quantity;
    char   type;   // 'P' = Purchase,  'S' = Sell

public:
    // ── Constructors ──────────────────────────────────────────
    Transaction() : quantity(0), type('P') {}

    Transaction(string tid, string dt, string pid, int qty, char tp)
        : transactionID(tid), date(dt), productID(pid),
          quantity(qty), type(tp) {}

    // ── Getters ───────────────────────────────────────────────
    string getTransactionID() const { return transactionID; }
    string getDate()          const { return date;          }
    string getProductID()     const { return productID;     }
    int    getQuantity()      const { return quantity;      }
    char   getType()          const { return type;          }

    // ── Convert to CSV line ───────────────────────────────────
    string toCSV() const {
        return transactionID + "," + date + "," + productID + ","
               + to_string(quantity) + "," + type;
    }

    // ── Build Transaction from CSV line ───────────────────────
    static Transaction fromCSV(const string& line) {
        stringstream ss(line);
        string tid, dt, pid, qty, tp;
        getline(ss, tid, ',');
        getline(ss, dt,  ',');
        getline(ss, pid, ',');
        getline(ss, qty, ',');
        getline(ss, tp,  ',');
        return Transaction(tid, dt, pid, stoi(qty), tp[0]);
    }
};

// ═════════════════════════════════════════════════════════════
//  CLASS 3: Inventory
//  Manages all products and transactions
// ═════════════════════════════════════════════════════════════

class Inventory {
private:
    vector<Product>     products;
    vector<Transaction> transactions;

    const string PRODUCTS_FILE     = "products.csv";
    const string TRANSACTIONS_FILE = "transactions.csv";

    // ── Print table header ────────────────────────────────────
    void printProductHeader() const {
        cout << left
             << setw(10) << "ID"
             << setw(20) << "Name"
             << setw(15) << "Category"
             << setw(12) << "Cost/Unit"
             << setw(10) << "Reorder"
             << setw(10) << "Stock"
             << setw(12) << "Amount"
             << "\n";
        printLine('-', 90);
    }

    // ── Search helpers ────────────────────────────────────────

    int findProductIndex(const string& id) const {
        for (int i = 0; i < (int)products.size(); i++)
            if (products[i].getProductID() == id)
                return i;
        return -1;
    }

    bool nameExists(const string& nm) const {
        for (const auto& p : products)
            if (p.getName() == nm)
                return true;
        return false;
    }

    bool transactionIDExists(const string& tid) const {
        for (const auto& t : transactions)
            if (t.getTransactionID() == tid)
                return true;
        return false;
    }

public:
    // ── Constructor: loads files on startup ───────────────────
    Inventory() {
        loadProducts();
        loadTransactions();
    }

    // ─────────────────────────────────────────────────────────
    //  FILE OPERATIONS
    // ─────────────────────────────────────────────────────────

    void loadProducts() {
        products.clear();
        ifstream file(PRODUCTS_FILE);
        if (!file.is_open()) return;
        string line;
        while (getline(file, line)) {
            if (!line.empty()) {
                Product p = Product::fromCSV(line);
                string cat = p.getCategory();
                transform(cat.begin(), cat.end(), cat.begin(), ::tolower);
                p.setCategory(cat);
                string nm = p.getName();
                transform(nm.begin(), nm.end(), nm.begin(), ::tolower);
                p.setName(nm);
                products.push_back(p);
            }
        }
        file.close();
    }

    void saveProducts() const {
        ofstream file(PRODUCTS_FILE);
        for (const auto& p : products)
            file << p.toCSV() << "\n";
        file.close();
    }

    void loadTransactions() {
        transactions.clear();
        ifstream file(TRANSACTIONS_FILE);
        if (!file.is_open()) return;
        string line;
        while (getline(file, line))
            if (!line.empty())
                transactions.push_back(Transaction::fromCSV(line));
        file.close();
    }

    void appendTransaction(const Transaction& t) {
        ofstream file(TRANSACTIONS_FILE, ios::app);
        file << t.toCSV() << "\n";
        file.close();
        transactions.push_back(t);
    }

    // ─────────────────────────────────────────────────────────
    //  OPTION 1 — Add New Product
    // ─────────────────────────────────────────────────────────
    void addProduct() {
        printLine('=');
        cout << "  ADD A NEW PRODUCT\n";
        printLine('=');

        string id, nm, cat;
        double cost;
        int    reorder, stock;

        // Product ID — must be unique
        while (true) {
            cout << "Enter Product ID    : ";
            cin >> id;
            if (findProductIndex(id) != -1)
                cout << "  This product already exists. Try a different ID.\n";
            else
                break;
        }

        // Product Name — must be unique (case-insensitive)
        clearInput();
        while (true) {
            cout << "Enter Product Name  : ";
            getline(cin, nm);
            transform(nm.begin(), nm.end(), nm.begin(), ::tolower);
            if (nm.empty())
                cout << "  Name cannot be empty.\n";
            else if (nameExists(nm))
                cout << "  This product name already exists. Try again.\n";
            else
                break;
        }

        // Category — normalize to lowercase so "Fruits" and "fruits" group together
        cout << "Enter Category      : ";
        getline(cin, cat);
        transform(cat.begin(), cat.end(), cat.begin(), ::tolower);

        // Cost per unit
        while (true) {
            cout << "Enter Cost per unit : ";
            if (cin >> cost && cost > 0) break;
            cout << "  Please enter a valid positive number.\n";
            clearInput();
        }

        // Reorder level
        while (true) {
            cout << "Enter Reorder level : ";
            if (cin >> reorder && reorder >= 0) break;
            cout << "  Please enter a valid non-negative integer.\n";
            clearInput();
        }

        // Stock level
        while (true) {
            cout << "Enter Stock level   : ";
            if (cin >> stock && stock >= 0) break;
            cout << "  Please enter a valid non-negative integer.\n";
            clearInput();
        }

        Product p(id, nm, cat, cost, reorder, stock);
        products.push_back(p);
        saveProducts();

        cout << "\n  Product added successfully!\n";
        if (p.isBelowReorder())
            cout << "  WARNING: Stock level is below reorder level!\n";

        clearInput();
    }

    // ─────────────────────────────────────────────────────────
    //  OPTION 2 — Purchase Stock
    // ─────────────────────────────────────────────────────────
    void purchaseStock() {
        printLine('=');
        cout << "  PURCHASE STOCK\n";
        printLine('=');

        string tid, pid;
        int qty;

        // Transaction ID — must be unique
        while (true) {
            cout << "Enter Transaction ID : ";
            cin >> tid;
            if (transactionIDExists(tid))
                cout << "  This transaction already exists. Try again.\n";
            else
                break;
        }

        string date = getCurrentDate();
        cout << "Date (auto-filled)   : " << date << "\n";

        // Product ID — must exist
        int idx;
        while (true) {
            cout << "Enter Product ID     : ";
            cin >> pid;
            idx = findProductIndex(pid);
            if (idx == -1)
                cout << "  Invalid Product ID. Try again.\n";
            else
                break;
        }

        cout << "Purchased Product    : " << products[idx].getName() << "\n";

        // Quantity
        while (true) {
            cout << "Enter Quantity       : ";
            if (cin >> qty && qty > 0) break;
            cout << "  Quantity must be greater than 0.\n";
            clearInput();
        }

        double total = qty * products[idx].getCostPerUnit();
        cout << "\n";
        printLine('-', 40);
        cout << "  Transaction Amount  : " << fixed << setprecision(2) << total << "\n";
        cout << "  Purchased Product   : " << products[idx].getName() << "\n";
        cout << "  Total Amount        : " << total << "\n";
        printLine('-', 40);

        // Update stock and save
        products[idx].setStockLevel(products[idx].getStockLevel() + qty);
        saveProducts();

        appendTransaction(Transaction(tid, date, pid, qty, 'P'));

        cout << "  Purchase recorded successfully!\n";
        if (products[idx].isBelowReorder())
            cout << "  WARNING: Stock level is still below reorder level!\n";

        clearInput();
    }

    // ─────────────────────────────────────────────────────────
    //  OPTION 3 — Sell Stock
    // ─────────────────────────────────────────────────────────
    void sellStock() {
        printLine('=');
        cout << "  SELL STOCK\n";
        printLine('=');

        string tid, pid;
        int qty;

        // Transaction ID — must be unique
        while (true) {
            cout << "Enter Transaction ID : ";
            cin >> tid;
            if (transactionIDExists(tid))
                cout << "  This transaction already exists. Try again.\n";
            else
                break;
        }

        string date = getCurrentDate();
        cout << "Date (auto-filled)   : " << date << "\n";

        // Product ID — must exist
        int idx;
        while (true) {
            cout << "Enter Product ID     : ";
            cin >> pid;
            idx = findProductIndex(pid);
            if (idx == -1)
                cout << "  Invalid Product ID. Try again.\n";
            else
                break;
        }

        cout << "Product Name         : " << products[idx].getName() << "\n";
        cout << "Current Stock        : " << products[idx].getStockLevel() << "\n";

        // Quantity
        while (true) {
            cout << "Enter Quantity       : ";
            if (cin >> qty && qty > 0) break;
            cout << "  Quantity must be greater than 0.\n";
            clearInput();
        }

        // Block sale if not enough stock
        if (qty > products[idx].getStockLevel()) {
            cout << "\n  WARNING: Not enough stock!\n";
            cout << "       Available stock : " << products[idx].getStockLevel() << "\n";
            cout << "       Sale is blocked. Returning to menu.\n";
            clearInput();
            return;
        }

        double total = qty * products[idx].getCostPerUnit();
        cout << "\n";
        printLine('-', 40);
        cout << "  Transaction Amount  : " << fixed << setprecision(2) << total << "\n";
        cout << "  Sold Product        : " << products[idx].getName() << "\n";
        cout << "  Total Amount        : " << total << "\n";
        printLine('-', 40);

        // Update stock and save
        products[idx].setStockLevel(products[idx].getStockLevel() - qty);
        saveProducts();

        appendTransaction(Transaction(tid, date, pid, qty, 'S'));

        cout << "  Sale recorded successfully!\n";
        if (products[idx].isBelowReorder())
            cout << "  WARNING: Stock level is now below reorder level!\n";

        clearInput();
    }

    // ─────────────────────────────────────────────────────────
    //  OPTION 4 — Search Product by ID
    // ─────────────────────────────────────────────────────────
    void searchProduct() {
        printLine('=');
        cout << "  SEARCH PRODUCT BY ID\n";
        printLine('=');

        string pid;
        cout << "Enter Product ID : ";
        cin >> pid;

        int idx = findProductIndex(pid);
        if (idx == -1) {
            cout << "  Invalid Product ID. No product found.\n";
        } else {
            cout << "\n";
            printLine('-', 40);
            cout << "  Product ID    : " << products[idx].getProductID()   << "\n"
                 << "  Product Name  : " << products[idx].getName()         << "\n"
                 << "  Category      : " << products[idx].getCategory()     << "\n"
                 << "  Cost per unit : " << fixed << setprecision(2)
                                         << products[idx].getCostPerUnit()  << "\n"
                 << "  Reorder level : " << products[idx].getReorderLevel() << "\n"
                 << "  Stock level   : " << products[idx].getStockLevel()   << "\n";
            printLine('-', 40);
            if (products[idx].isBelowReorder())
                cout << "  WARNING: Stock is below reorder level!\n";
        }

        clearInput();
    }

    // ─────────────────────────────────────────────────────────
    //  OPTION 5 — Delete Product
    // ─────────────────────────────────────────────────────────
    void deleteProduct() {
        printLine('=');
        cout << "  DELETE A PRODUCT\n";
        printLine('=');

        string pid;
        cout << "Enter Product ID : ";
        cin >> pid;

        int idx = findProductIndex(pid);
        if (idx == -1) {
            cout << "  Invalid Product ID. No product found.\n";
            clearInput();
            return;
        }

        string productName = products[idx].getName();
        cout << "\n  Product found  : " << productName << "\n";

        string confirm;
        cout << "  Are you sure you want to delete "
             << productName << "? (yes/no) : ";
        cin >> confirm;
        transform(confirm.begin(), confirm.end(), confirm.begin(), ::tolower);

        if (confirm == "yes") {
            products.erase(products.begin() + idx);
            saveProducts();
            cout << "  " << pid << " - " << productName << " is Deleted.\n";
        } else {
            cout << "  Delete cancelled. Returning to menu.\n";
        }

        clearInput();
    }

    // ─────────────────────────────────────────────────────────
    //  OPTION 6 — Show Report of Inventory
    // ─────────────────────────────────────────────────────────
    void showReport() {
        printLine('=');
        cout << "  REPORT OF INVENTORY\n";
        printLine('=');

        if (products.empty()) {
            cout << "  No products in inventory.\n";
            return;
        }

        // Sort by category, then by product ID within each category
        vector<Product> sorted = products;
        sort(sorted.begin(), sorted.end(),
             [](const Product& a, const Product& b) {
                 if (a.getCategory() != b.getCategory())
                     return a.getCategory() < b.getCategory();
                 return a.getProductID() < b.getProductID();
             });

        double grandTotal    = 0.0;
        string currentCat    = "";

        for (const auto& p : sorted) {
            if (p.getCategory() != currentCat) {
                currentCat = p.getCategory();
                string displayCat = currentCat;
                if (!displayCat.empty()) displayCat[0] = toupper(displayCat[0]);
                cout << "\n  Category : " << displayCat << "\n";
                printLine('-', 90);
                printProductHeader();
            }
            p.displayRow();
            grandTotal += p.getAmount();
        }

        cout << "\n";
        printLine('=');
        cout << "  TOTAL INVENTORY VALUE : "
             << fixed << setprecision(2) << grandTotal << "\n";
        printLine('=');
    }
};

// ═════════════════════════════════════════════════════════════
//  MAIN
// ═════════════════════════════════════════════════════════════

int main() {

    // Welcome banner
    printLine('=');
    cout << "  Date : " << getCurrentDate()
         << "                 Time : " << getCurrentTime() << "\n";
    printLine('=');
    cout << "\n"
         << "       WELCOME TO INVENTORY MANAGEMENT SYSTEM\n"
         << "\n";
    printLine('=');

    // Create inventory object — automatically loads products.csv & transactions.csv
    Inventory inventory;

    int choice;

    while (true) {
        cout << "\n";
        printLine('=');
        cout << "  MAIN MENU\n";
        printLine('=');
        cout << "  1. Add a New Product\n";
        cout << "  2. Purchase Stock\n";
        cout << "  3. Sell Stock\n";
        cout << "  4. Search Product by Product ID\n";
        cout << "  5. Delete a Product\n";
        cout << "  6. Show Report of Inventory\n";
        cout << "  7. Exit\n";
        printLine();
        cout << "  Enter your choice : ";

        if (!(cin >> choice)) {
            cout << "  Invalid input. Please enter a number (1-7).\n";
            clearInput();
            continue;
        }

        cout << "\n";

        switch (choice) {
            case 1: inventory.addProduct();    break;
            case 2: inventory.purchaseStock(); break;
            case 3: inventory.sellStock();     break;
            case 4: inventory.searchProduct(); break;
            case 5: inventory.deleteProduct(); break;
            case 6: inventory.showReport();    break;
            case 7:
                printLine('=');
                cout << "  Thank you for using our program!\n";
                printLine('=');
                return 0;
            default:
                cout << "  Invalid Choice. Please enter a number between 1 and 7.\n";
        }
    }

    return 0;
}