// =====================================================================
//  CAFE MANAGEMENT SYSTEM  (console program)
//
//  Three actors use the program:
//    Manager  - runs the cafe: staff, inventory, payroll and reports
//    Waiter   - takes orders, serves tables and confirms customer orders
//    Customer - orders from the table; the order goes to one waiter
//               (customers do not need an account)
//
//  Many cafes can be registered. Each cafe has its own menu, staff, tables,
//  settings and orders. A manager registers a new cafe from the Staff door.
//
//  Customers scan the QR code on their table. The code holds the cafe and the table
//  number, so a customer never chooses a cafe or types a table. The system assigns
//  a waiter, who accepts the order and delivers it to that table.
//
//  The welcome screen has one door for customers and a separate one for staff.
//  Staff (manager and waiter) sign in or sign up with an ID and a PIN.
//
//  ---------------------------------------------------------------------
//  HOW TO TRY THE DEMO  (mock cafe "Sunrise Cafe", see LOAD_MOCK_DATA below)
//  ---------------------------------------------------------------------
//
//  CUSTOMER  (welcome screen -> 1. Customer)
//    The program asks: "QR code (0 to cancel):"
//    Type the text printed under the table's QR code: <cafe code>-<table number>
//      Example:  CAFE1-5   = cafe code CAFE1 (Sunrise Cafe), table 5
//      Sunrise Cafe has 10 tables, so CAFE1-1 to CAFE1-10 work. Capitals or small
//      letters are both fine. Type 0 to cancel.
//    No cafe to choose, no table to type, no account: the QR code holds all of it.
//    The manager can list every table's code in Settings -> Show the table QR codes.
//
//  STAFF  (welcome screen -> 2. Staff)
//    1. Manager sign in   2. Waiter sign in   -> the program asks:
//         "Enter the cafe number (0 to go back):"
//         Type the number next to the cafe in the list (Sunrise Cafe is 1),
//         then the staff ID and the PIN.
//    3. Register a new cafe -> for a cafe that is not in the system yet. It asks for
//         the cafe name, table count, VAT rate and a join code, then the first manager
//         signs up. The new cafe gets the next cafe number and cafe code
//         (for example number 2 and code CAFE2, so its tables are CAFE2-1, CAFE2-2 ...).
//    4. Waiter sign up -> choose the cafe number, then type that cafe's join code.
//
//  DEMO ACCOUNTS  (for testing only; they are never shown on screen)
//    Manager:  ID 105,          PIN 1234
//    Waiters:  ID 101 to 104,   PIN 1111
//    Join code for new waiters in Sunrise Cafe:  CAFE2026
//      (a manager also sees the join code on the manager panel)
//    In the demo Selam (101) and Dawit (102) are already marked present.
//    Genet (103) and Yonatan (104) are absent: the manager marks them present in
//    Staff -> Attendance before they can take orders or be given customer orders.
//
//  THE ORDER JOURNEY
//    Customer scans the QR code and sends an order -> the system assigns a waiter ->
//    the waiter accepts it (Cafe orders -> Customer orders and delivery) ->
//    the waiter delivers it and marks it delivered -> at the end the waiter closes
//    the table when the customer has paid.
// =====================================================================

#include <iostream>
#include <iomanip>
#include <string>
#include <limits>
#include <cctype>

using namespace std;
const bool LOAD_MOCK_DATA = true;

// mock cafe settings (only used when LOAD_MOCK_DATA is true)
const string MOCK_CAFE_NAME = "Sunrise Cafe";
const int MOCK_TABLE_COUNT = 10;
const float MOCK_VAT_RATE = 15.0f;
const string MOCK_CAFE_CODE = "CAFE1";       // table QR codes of the mock cafe look like CAFE1-5
const string MOCK_JOIN_CODE = "CAFE2026";    // a new waiter types this code to join the cafe
const float DEFAULT_WAITER_SALARY = 8000.00f;   // salary given to a waiter who signs up
const int MAX_PIN_TRIES = 3;                    // wrong PIN attempts before sign in stops

// ---------- SIZE LIMITS ----------
const int MAX_ITEMS = 100;      // most menu items
const int MAX_TABLES = 100;     // most tables
const int MAX_LINES = 100;      // most different items on one order
const int MAX_STAFF = 100;      // most staff accounts
const int MAX_PENDING = 50;     // customer orders waiting for a waiter
const int MAX_CAFES = 5;        // most cafes registered in the system

// ---------- PAY RULES ----------
const int WORKING_DAYS = 30;                  // days in a pay month
const float COMMISSION_RATE = 3.0f;           // % of a waiter's sales paid as commission
const float PENSION_RATE = 7.0f;              // % of gross pay the employee pays
const float EMPLOYER_PENSION_RATE = 11.0f;    // % of gross pay the cafe pays on top

// ---------- SCREEN LOOK ----------
const int UI_WIDTH = 44;        // width of the lines drawn around titles

// ---------- DATA TYPES ----------

// basic settings of the cafe
struct CafeConfig {
    string cafeName;
    int tableCount;
    float vatRate;          // % added to every bill
    string cafeCode;        // short code of the cafe, the first part of every table QR code
    string joinCode;        // new waiters type this code to join the cafe
};
// one item on the menu
struct InventoryItem {
    int id;
    string name;
    int stock;              // units left
    float price;
    int sold;               // total units sold (counted when a table is paid)
};
// one line of an order: an item and how many
struct OrderLine {
    int itemid;
    int qty;
};
// the order of one table
struct TableOrder {
    bool open;              // true while the table has an unpaid order
    OrderLine lines[MAX_LINES];
    int lineCount;
    int waiterId;           // waiter serving this table, 0 = none
};
// a staff account (manager or waiter)
struct Staff {
    int id;                 // used to sign in
    string name;
    string role;            // "Waiter" or "Manager"
    float salary;           // monthly salary
    float totalSales;       // this month, added automatically when a table is paid
    int daysWorked;         // this month
    float damageDeduction;  // birr taken from pay for damage
    float disciplinaryDeduction;
    bool presentToday;      // set by the manager in Attendance
    string pin;             // used to sign in (a real system would store it scrambled)
};
// an order sent by a customer, waiting for a waiter to accept it
struct PendingOrder {
    int tableNo;
    int waiterId;           // the waiter who will see it and deliver it
    int status;             // 0 = waiting for the waiter, 1 = accepted, to be delivered
    OrderLine lines[MAX_LINES];
    int lineCount;
};
// the result of a pay calculation for one staff member
struct PayResult
{
    float earned;           // salary for the days worked
    float commission;       // waiters only
    float gross;            // earned + commission
    float pension;          // employee pension
    float taxable;          // gross - pension
    float incomeTax;
    float otherDeductions;  // damage + disciplinary
    float net;              // what the staff member takes home
    float employerPension;  // paid by the cafe, not taken from the staff member
};
// cafe-wide totals since the program started
struct CafeStats {
    float revenue;          // sales before VAT
    float vatCollected;
    int billsClosed;
};
// one registered cafe with everything that belongs to it
// (cafes are kept apart: a cafe's staff, menu and orders are never mixed with another cafe's)
struct Cafe {
    CafeConfig config;
    InventoryItem inventory[MAX_ITEMS];
    int inventoryCount;
    Staff staff[MAX_STAFF];
    int staffCount;
    TableOrder tables[MAX_TABLES];
    PendingOrder pending[MAX_PENDING];
    int pendingCount;
    CafeStats stats;
};
// returns array index of the item, or -1 if not found
int findItem(InventoryItem inventory[], int count, int id)
{
    for (int i = 0; i < count; i++)
        if (inventory[i].id == id) return i;
    return -1;
}
// returns array index of the staff member, or -1 if not found
int findStaff(Staff staff[], int count, int id)
{
    for (int i = 0; i < count; i++)
        if (staff[i].id == id) return i;
    return -1;
}
// reads an int safely: if the user types a letter, clear the error and return 0
int readInt()
{
    int value;
    if (!(cin >> value)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return 0;
    }
    return value;
}
void printLine(char c)
{
    cout << string(UI_WIDTH, c) << endl;
}
// prints a boxed title, used at the top of every screen
void printHeader(const string &title)
{
    printLine('=');
    cout << " " << title << endl;
    printLine('=');
}
// prints a thin line to separate parts of a screen
void printDivider()
{
    printLine('-');
}
float readFloat()
{
    float value;
    if (!(cin >> value)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return -1;
    }
    return value;
}
string readText(const string &prompt)
{
    cout << prompt;
    string text;
    getline(cin >> ws, text);   // "ws" skips the Enter left behind by an earlier number
    return text;
}
// true if the text is only digits and its length is between minLen and maxLen
bool onlyDigits(const string &text, int minLen, int maxLen)
{
    if ((int)text.size() < minLen || (int)text.size() > maxLen) return false;
    for (size_t i = 0; i < text.size(); i++)
        if (!isdigit((unsigned char)text[i])) return false;
    return true;
}
// the next free staff ID (staff IDs start at 101)
int nextStaffId(Staff staff[], int staffCount)
{
    int maxId = 100;
    for (int i = 0; i < staffCount; i++)
        if (staff[i].id > maxId) maxId = staff[i].id;
    return maxId + 1;
}
// progressive monthly employment income tax (Ethiopia, Proclamation 1395/2025)
float calculateIncomeTax(float taxable)
{
    const float limits[] = {2000, 4000, 7000, 10000, 14000};
    const float rates[]  = {0, 15, 20, 25, 30, 35};   // % per band
    float tax = 0, lower = 0;

    for (int i = 0; i < 5; i++)
    {
        if (taxable > limits[i]) {
            tax += (limits[i] - lower) * rates[i] / 100;   // full band
            lower = limits[i];
        } else {
            return tax + (taxable - lower) * rates[i] / 100; // partial band
        }
    }
    return tax + (taxable - lower) * rates[5] / 100;       // above 14,000
}
// works out one staff member's pay for the month: earned salary + commission (waiters only), minus pension, income tax and other deductions
PayResult calculatePay(const Staff &s)
{
    PayResult p;
    p.earned = s.salary / WORKING_DAYS * s.daysWorked;
    p.commission = (s.role == "Waiter") ? s.totalSales * COMMISSION_RATE / 100 : 0;
    p.gross = p.earned + p.commission;

    p.pension   = p.gross * PENSION_RATE / 100;
    p.taxable   = p.gross - p.pension;
    p.incomeTax = calculateIncomeTax(p.taxable);
    p.otherDeductions = s.damageDeduction + s.disciplinaryDeduction;

    p.net = p.gross - p.pension - p.incomeTax - p.otherDeductions;
    if (p.net < 0) p.net = 0;

    p.employerPension = p.gross * EMPLOYER_PENSION_RATE / 100;
    return p;
}
// asks for a new PIN twice; returns true (and fills pin) only if it is valid and both entries match
bool readNewPin(string &pin)
{
    pin = readText("Choose a PIN (4-6 digits): ");
    if (!onlyDigits(pin, 4, 6))
    {
        cout << "A PIN must be 4 to 6 digits." << endl;
        return false;
    }

    string again = readText("Repeat the PIN: ");
    if (again != pin)
    {
        cout << "The PINs do not match." << endl;
        return false;
    }
    return true;
}
// signs a staff member in with their ID and PIN
// role is "Manager" or "Waiter": an ID of the other role is refused
// returns the staff index, or -1 if the user cancels or runs out of tries
int staffSignIn(Staff staff[], int staffCount, const string &role, const string &cafeName)
{
    printHeader(cafeName + " - " + role + " Sign In");
    cout << "Enter your ID (0 to cancel): ";
    int id = readInt();
    if (id == 0) return -1;

    int k = findStaff(staff, staffCount, id);

    for (int tries = MAX_PIN_TRIES; tries > 0; tries--)
    {
        string pin = readText("Enter your PIN: ");

        // one message for a wrong ID, a wrong role and a wrong PIN,
        // so nobody can find out which IDs exist
        if (k != -1 && staff[k].role == role && staff[k].pin == pin)
        {
            cout << "Welcome, " << staff[k].name << "." << endl;
            return k;
        }
        cout << "Wrong ID or PIN. Tries left: " << tries - 1 << endl;
    }
    return -1;
}
// manager sign up: only the first manager of a new cafe can use this
// returns the new staff index, or -1 if sign up failed
int managerSignUp(Staff staff[], int &staffCount)
{
    printHeader("Manager Sign Up");

    // later managers are added by a manager in the Staff menu, not here
    for (int i = 0; i < staffCount; i++)
    {
        if (staff[i].role == "Manager")
        {
            cout << "This cafe already has a manager. Ask them to add you in the Staff menu." << endl;
            return -1;
        }
    }

    if (staffCount >= MAX_STAFF)
    {
        cout << "Staff list is full." << endl;
        return -1;
    }

    Staff m;
    m.name = readText("Enter your full name: ");
    if (m.name.empty()) return -1;

    if (!readNewPin(m.pin)) return -1;

    cout << "Enter your monthly salary: ";
    m.salary = readFloat();
    if (m.salary <= 0)
    {
        cout << "Salary must be above 0." << endl;
        return -1;
    }

    // everything else starts at zero
    m.id = nextStaffId(staff, staffCount);
    m.role = "Manager";
    m.totalSales = 0;
    m.daysWorked = 0;
    m.damageDeduction = 0;
    m.disciplinaryDeduction = 0;
    m.presentToday = false;

    staff[staffCount] = m;
    staffCount++;

    cout << "Account created. Your manager ID is " << m.id << ". Remember it with your PIN." << endl;
    return staffCount - 1;
}
// waiter sign up: needs the staff join code from the manager
// returns the new staff index, or -1 if sign up failed
int waiterSignUp(Staff staff[], int &staffCount, const string &joinCode)
{
    printHeader("Waiter Sign Up");

    if (staffCount >= MAX_STAFF)
    {
        cout << "Staff list is full." << endl;
        return -1;
    }

    string code = readText("Enter the staff join code from your manager: ");
    if (code != joinCode)
    {
        cout << "Wrong join code." << endl;
        return -1;
    }

    Staff w;
    w.name = readText("Enter your full name: ");
    if (w.name.empty()) return -1;

    if (!readNewPin(w.pin)) return -1;

    // the manager can see the salary in the Staff menu; new waiters start on the default
    w.id = nextStaffId(staff, staffCount);
    w.role = "Waiter";
    w.salary = DEFAULT_WAITER_SALARY;
    w.totalSales = 0;
    w.daysWorked = 0;
    w.damageDeduction = 0;
    w.disciplinaryDeduction = 0;
    w.presentToday = false;

    staff[staffCount] = w;
    staffCount++;

    cout << "Account created. Your waiter ID is " << w.id << ". Remember it with your PIN." << endl;
    cout << "The manager must mark you present before you can take orders." << endl;
    return staffCount - 1;
}
// shows the registered cafes and asks which one
// returns the cafe index, or -1 if there are none or the user goes back
int chooseCafe(Cafe cafes[], int cafeCount)
{
    printHeader("Choose a Cafe");

    if (cafeCount == 0)
    {
        cout << "No cafe is registered yet." << endl;
        return -1;
    }

    for (int i = 0; i < cafeCount; i++)
        cout << i + 1 << ". " << cafes[i].config.cafeName << endl;

    cout << "Enter the cafe number (0 to go back): ";
    int n = readInt();

    if (n < 1 || n > cafeCount)
    {
        if (n != 0) cout << "Invalid choice." << endl;
        return -1;
    }
    return n - 1;
}
// registers a cafe that is not in the system yet:
// asks for the cafe's settings (this is the only place they are asked), then its first manager signs up
// returns the staff index of the new manager, or -1 if it failed; cafeIndex gets the new cafe's index
int registerCafe(Cafe cafes[], int &cafeCount, int &cafeIndex)
{
    printHeader("Register a New Cafe");

    if (cafeCount >= MAX_CAFES)
    {
        cout << "The system is full: no more cafes can be registered." << endl;
        return -1;
    }

    // 1. cafe name: must not be used by another cafe
    string name = readText("Enter the cafe name: ");
    if (name.empty()) return -1;
    for (int i = 0; i < cafeCount; i++)
    {
        if (cafes[i].config.cafeName == name)
        {
            cout << "A cafe with this name is already registered." << endl;
            return -1;
        }
    }

    // 2. number of tables (the manager can change it later in Settings)
    cout << "Enter the table count (1-" << MAX_TABLES << "): ";
    int tableCount = readInt();
    if (tableCount < 1 || tableCount > MAX_TABLES)
    {
        cout << "Invalid table count." << endl;
        return -1;
    }

    // 3. VAT rate added to every bill
    cout << "Enter the VAT rate (0-100): ";
    float vat = readFloat();
    if (vat < 0 || vat > 100)
    {
        cout << "Invalid VAT rate." << endl;
        return -1;
    }

    // 4. the code new waiters need to join this cafe
    string code = readText("Choose a staff join code (4-12 characters, no spaces): ");
    if (code.size() < 4 || code.size() > 12 || code.find(' ') != string::npos)
    {
        cout << "Invalid join code." << endl;
        return -1;
    }

    // 5. fill the next free cafe slot and let the first manager sign up
    Cafe &c = cafes[cafeCount];
    c.config.cafeName = name;
    c.config.tableCount = tableCount;
    c.config.vatRate = vat;
    c.config.joinCode = code;
    c.config.cafeCode = "CAFE" + to_string(cafeCount + 1);   // CAFE1, CAFE2, ... never the same twice
    c.inventoryCount = 0;
    c.staffCount = 0;
    c.pendingCount = 0;

    int k = managerSignUp(c.staff, c.staffCount);
    if (k == -1) return -1;     // sign up failed: the cafe is not counted, so it is not registered

    cafeIndex = cafeCount;
    cafeCount++;
    cout << name << " is now registered. Its cafe code is " << c.config.cafeCode << "." << endl;
    cout << "Add your menu items in Inventory and print the table QR codes from Settings." << endl;
    return k;
}
// Staff entrance: sign in, register a new cafe, or join a cafe as a waiter
// returns true when someone got in; cafeIndex tells which cafe and staffId who
bool staffEntranceScreen(Cafe cafes[], int &cafeCount, int &cafeIndex, int &staffId)
{
    int choice;

    do
    {
        printHeader("Staff");
        cout << "1. Manager sign in" << endl;
        cout << "2. Waiter sign in" << endl;
        cout << "3. Register a new cafe (new manager)" << endl;
        cout << "4. Waiter sign up (join a cafe)" << endl;
        cout << "5. Back" << endl;

        choice = readInt();

        if (choice == 1 || choice == 2)
        {
            // sign in: pick the cafe first, then check the ID and PIN against that cafe's staff
            string roleName = (choice == 1) ? "Manager" : "Waiter";
            int ci = chooseCafe(cafes, cafeCount);

            if (ci != -1)
            {
                Cafe &c = cafes[ci];
                int k = staffSignIn(c.staff, c.staffCount, roleName, c.config.cafeName);
                if (k != -1)
                {
                    cafeIndex = ci;
                    staffId = c.staff[k].id;
                    return true;
                }
            }
        }
        else if (choice == 3)
        {
            // the cafe is not in the system yet: set it up and make this person its manager
            int ci = -1;
            int k = registerCafe(cafes, cafeCount, ci);
            if (k != -1)
            {
                cafeIndex = ci;
                staffId = cafes[ci].staff[k].id;
                return true;
            }
        }
        else if (choice == 4)
        {
            // a new waiter joins an existing cafe with that cafe's join code
            int ci = chooseCafe(cafes, cafeCount);
            if (ci != -1)
            {
                Cafe &c = cafes[ci];
                int k = waiterSignUp(c.staff, c.staffCount, c.config.joinCode);
                if (k != -1)
                {
                    cafeIndex = ci;
                    staffId = c.staff[k].id;
                    return true;
                }
            }
        }
        else if (choice != 5)
        {
            cout << "Invalid choice! Try again." << endl;
        }
    } while (choice != 5);

    return false;
}
// a manager can use every table; a waiter only the tables they serve
bool canAccessTable(const TableOrder &t, const Staff &user)
{
    return user.role == "Manager" || t.waiterId == user.id;
}
// adds up price x quantity for a list of order lines (before VAT)
float linesSubtotal(const OrderLine lines[], int lineCount, InventoryItem inventory[], int inventoryCount)
{
    float sum = 0;
    for (int i = 0; i < lineCount; i++)
    {
        int k = findItem(inventory, inventoryCount, lines[i].itemid);
        if (k != -1) sum += inventory[k].price * lines[i].qty;
    }
    return sum;
}
// subtotal of a table's order (before VAT)
float tableSubtotal(const TableOrder &t, InventoryItem inventory[], int inventoryCount)
{
    return linesSubtotal(t.lines, t.lineCount, inventory, inventoryCount);
}
// how busy a waiter is: open tables plus customer orders waiting for them
int workload(int waiterId, TableOrder tables[], int tableCount, PendingOrder pending[], int pendingCount)
{
    int n = 0;
    for (int i = 0; i < tableCount; i++)
        if (tables[i].lineCount > 0 && tables[i].waiterId == waiterId) n++;
    for (int i = 0; i < pendingCount; i++)
        if (pending[i].waiterId == waiterId) n++;
    return n;
}
// the present waiter with the least work; returns the staff index, or -1 if none is present
int pickWaiter(Staff staff[], int staffCount, TableOrder tables[], int tableCount, PendingOrder pending[], int pendingCount)
{
    int best = -1, bestLoad = 0;
    for (int i = 0; i < staffCount; i++)
    {
        if (staff[i].role != "Waiter" || !staff[i].presentToday) continue;

        int load = workload(staff[i].id, tables, tableCount, pending, pendingCount);
        if (best == -1 || load < bestLoad)
        {
            best = i;
            bestLoad = load;
        }
    }
    return best;
}
// prints one table's order with the name of the waiter serving it
void printTableOrder(const TableOrder &t, int tableNo, InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount)
{
    int w = findStaff(staff, staffCount, t.waiterId);
    cout << "---- Table " << tableNo << " (Waiter: "
         << (w == -1 ? string("unknown") : staff[w].name) << ") ----" << endl;

    for (int j = 0; j < t.lineCount; j++)
    {
        int k = findItem(inventory, inventoryCount, t.lines[j].itemid);
        cout << left << setw(20) << inventory[k].name << "x" << t.lines[j].qty << endl;
    }
}
// prints who is present today and how many days each person has worked this month
void printAttendance(Staff staff[], int staffCount)
{
    cout << left << setw(6) << "ID" << setw(15) << "NAME" << setw(12) << "ROLE"
         << setw(10) << "TODAY" << "DAYSWORKED" << endl;

    int present = 0;
    for (int i = 0; i < staffCount; i++)
    {
        if (staff[i].presentToday) present++;
        cout << left << setw(6) << staff[i].id << setw(15) << staff[i].name
             << setw(12) << staff[i].role
             << setw(10) << (staff[i].presentToday ? "Present" : "Absent")
             << staff[i].daysWorked << endl;
    }
    printDivider();
    cout << "Present today: " << present << " / " << staffCount << endl;
}
// Reports 1: cafe-wide totals, open tables and items sold
void showSalesSummary(const CafeStats &stats, TableOrder tables[], int tableCount, InventoryItem inventory[], int inventoryCount, float vatRate)
{
    printHeader("Sales Summary (since the program started)");
    cout << "Bills paid:          " << stats.billsClosed << endl;
    cout << "Sales (before VAT):  " << stats.revenue << endl;
    cout << "VAT collected:       " << stats.vatCollected << endl;
    cout << "Total received:      " << stats.revenue + stats.vatCollected << endl;
    if (stats.billsClosed > 0)
        cout << "Average bill:        " << (stats.revenue + stats.vatCollected) / stats.billsClosed << endl;

    int openTables = 0;
    float openValue = 0;
    for (int i = 0; i < tableCount; i++)
    {
        if (tables[i].lineCount > 0)
        {
            openTables++;
            openValue += tableSubtotal(tables[i], inventory, inventoryCount);
        }
    }
    cout << "Open tables:         " << openTables << " (unpaid, with VAT: "
         << openValue * (1 + vatRate / 100) << ")" << endl;

    printDivider();
    cout << left << setw(6) << "ID" << setw(20) << "Item" << setw(8) << "Sold" << "Sales value" << endl;

    int best = -1;
    for (int i = 0; i < inventoryCount; i++)
    {
        cout << left << setw(6) << inventory[i].id << setw(20) << inventory[i].name
             << setw(8) << inventory[i].sold << inventory[i].sold * inventory[i].price << endl;

        if (inventory[i].sold > 0 && (best == -1 || inventory[i].sold > inventory[best].sold))
            best = i;
    }

    if (best == -1)
        cout << "No items sold yet." << endl;
    else
        cout << "Best seller: " << inventory[best].name << " (" << inventory[best].sold << " sold)" << endl;
}
// Reports 2: each waiter's sales, commission and open tables
void showWaiterSales(Staff staff[], int staffCount, TableOrder tables[], int tableCount, InventoryItem inventory[], int inventoryCount)
{
    printHeader("Sales per Waiter (this month)");
    cout << left << setw(6) << "ID" << setw(14) << "NAME" << setw(10) << "TODAY"
         << setw(12) << "SALES" << setw(12) << "COMMISSION" << setw(8) << "TABLES" << "OPEN VALUE" << endl;

    for (int i = 0; i < staffCount; i++)
    {
        if (staff[i].role != "Waiter") continue;

        PayResult p = calculatePay(staff[i]);

        int openCount = 0;
        float openValue = 0;
        for (int t = 0; t < tableCount; t++)
        {
            if (tables[t].lineCount > 0 && tables[t].waiterId == staff[i].id)
            {
                openCount++;
                openValue += tableSubtotal(tables[t], inventory, inventoryCount);
            }
        }
        cout << left << setw(6) << staff[i].id << setw(14) << staff[i].name
             << setw(10) << (staff[i].presentToday ? "Present" : "Absent")
             << setw(12) << staff[i].totalSales << setw(12) << p.commission
             << setw(8) << openCount << openValue << endl;
    }
}
// Reports 3: every table that has an unpaid order
void showOpenTables(TableOrder tables[], int tableCount, InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, float vatRate)
{
    printHeader("Open Tables");

    bool any = false;
    for (int i = 0; i < tableCount; i++)
    {
        if (tables[i].lineCount > 0)
        {
            any = true;
            printTableOrder(tables[i], i + 1, inventory, inventoryCount, staff, staffCount);
            float sub = tableSubtotal(tables[i], inventory, inventoryCount);
            cout << "Subtotal: " << sub << "   Total with VAT: " << sub * (1 + vatRate / 100) << endl;
        }
    }
    if (!any) cout << "No open tables." << endl;
}
// Reports 5: stock levels, stock value and low-stock items
void showInventoryReport(InventoryItem inventory[], int inventoryCount)
{
    printHeader("Inventory Report");
    cout << left << setw(6) << "ID" << setw(20) << "Item" << setw(8) << "Stock"
         << setw(10) << "Price" << "Stock value" << endl;

    float totalValue = 0;
    for (int i = 0; i < inventoryCount; i++)
    {
        float value = inventory[i].stock * inventory[i].price;
        totalValue += value;
        cout << left << setw(6) << inventory[i].id << setw(20) << inventory[i].name
             << setw(8) << inventory[i].stock << setw(10) << inventory[i].price << value << endl;
    }
    printDivider();
    cout << "Total stock value: " << totalValue << endl;

    cout << "Low stock (below 10): ";
    bool any = false;
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i].stock < 10)
        {
            if (any) cout << ", ";
            cout << inventory[i].name << " (" << inventory[i].stock << ")";
            any = true;
        }
    }
    if (!any) cout << "none";
    cout << endl;
}
// Reports 6: total pay and the total cost of the staff to the cafe
void showPayrollSummary(Staff staff[], int staffCount)
{
    printHeader("Payroll Summary");

    float totalGross = 0, totalNet = 0, totalEmployerPension = 0;
    for (int i = 0; i < staffCount; i++)
    {
        PayResult p = calculatePay(staff[i]);
        totalGross += p.gross;
        totalNet += p.net;
        totalEmployerPension += p.employerPension;
    }

    cout << "Staff count:                  " << staffCount << endl;
    cout << "Total gross pay:              " << totalGross << endl;
    cout << "Total net (paid to staff):    " << totalNet << endl;
    cout << "Employer pension (cafe pays): " << totalEmployerPension << endl;
    cout << "Total cost to cafe:           " << totalGross + totalEmployerPension << endl;
}
// what a waiter sees under Reports: only their own numbers
void showMyReport(Staff staff[], int staffCount, int me, TableOrder tables[], int tableCount, InventoryItem inventory[], int inventoryCount, float vatRate)
{
    PayResult p = calculatePay(staff[me]);

    printHeader("My Report");
    cout << "Name:             " << staff[me].name << endl;
    cout << "Today:            " << (staff[me].presentToday ? "Present" : "Absent") << endl;
    cout << "Days worked:      " << staff[me].daysWorked << " / " << WORKING_DAYS << endl;
    cout << "My sales (month): " << staff[me].totalSales << endl;
    cout << "My commission:    " << p.commission << endl;
    printDivider();

    bool any = false;
    for (int i = 0; i < tableCount; i++)
    {
        if (tables[i].lineCount > 0 && tables[i].waiterId == staff[me].id)
        {
            any = true;
            printTableOrder(tables[i], i + 1, inventory, inventoryCount, staff, staffCount);
            float sub = tableSubtotal(tables[i], inventory, inventoryCount);
            cout << "Subtotal: " << sub << "   Total with VAT: " << sub * (1 + vatRate / 100) << endl;
        }
    }
    if (!any) cout << "You have no open tables." << endl;
}
// (so that main() and other functions can call functions that are written further down)
void handleCafeOrders(TableOrder tables[], int tableCount, float vatRate, InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, int me, CafeStats &stats, PendingOrder pending[], int &pendingCount);
void handlePendingOrders(TableOrder tables[], int tableCount, InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, int me, PendingOrder pending[], int &pendingCount);
void handleStoreSales();
void handleInventory(InventoryItem inventory[], int &inventoryCount);
void handleStaff(Staff staff[], int &staffCount, int currentId);
void handleReports(Staff staff[], int staffCount, int me, TableOrder tables[], int tableCount, InventoryItem inventory[], int inventoryCount, const CafeStats &stats, float vatRate);
void handleSettings(CafeConfig &config, TableOrder tables[], PendingOrder pending[], int pendingCount);
void staffSession(CafeConfig &config, int currentId, TableOrder tables[], InventoryItem inventory[], int &inventoryCount, Staff staff[], int &staffCount, CafeStats &stats, PendingOrder pending[], int &pendingCount);
void showCustomerMenu(InventoryItem inventory[], int inventoryCount);
bool scanQrCode(Cafe cafes[], int cafeCount, int &cafeIndex, int &tableNo);
void showOrderStatus(int tableNo, TableOrder tables[], InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, PendingOrder pending[], int pendingCount, float vatRate);
void placeCustomerOrder(int tableNo, TableOrder tables[], int tableCount, InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, PendingOrder pending[], int &pendingCount);
void handleCustomer(const string &cafeName, int tableNo, TableOrder tables[], int tableCount, float vatRate, InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, PendingOrder pending[], int &pendingCount);

// registers the example cafe "Sunrise Cafe" with example data, so the program can be tried
// without typing anything (used when LOAD_MOCK_DATA is true)
void loadMockData(Cafe &cafe)
{
    cafe.config.cafeName = MOCK_CAFE_NAME;
    cafe.config.tableCount = MOCK_TABLE_COUNT;
    cafe.config.vatRate = MOCK_VAT_RATE;
    cafe.config.cafeCode = MOCK_CAFE_CODE;
    cafe.config.joinCode = MOCK_JOIN_CODE;
    // menu items: id, name, stock, price, units sold so far
    const InventoryItem items[] = {
        {101, "Coffee",         50, 55.99f, 35},
        {102, "Milk",            8, 50.67f, 12},     // low stock, show in reports
        {103, "Banana Bread",   30, 40.67f, 18},
        {104, "Tea",            40, 30.00f, 22},
        {105, "Club Sandwich",  20, 120.00f, 9},
        {106, "Chocolate Cake", 15, 85.50f, 14}
    };
    cafe.inventoryCount = 6;
    for (int i = 0; i < cafe.inventoryCount; i++)
        cafe.inventory[i] = items[i];
    // staff: id, name, role, salary, sales this month, days worked,
    //        damage deduction, disciplinary deduction, present today, PIN
    const Staff people[] = {
        {101, "Selam",      "Waiter",  8000.00f, 3700.00f, 12, 0, 0, true,  "1111"},
        {102, "Dawit",      "Waiter",  8000.00f, 2536.75f, 12, 0, 0, true,  "1111"},
        {103, "Genet",      "Waiter",  8000.00f,    0.00f, 11, 0, 0, false, "1111"},
        {104, "Yonatan",    "Waiter",  8000.00f,    0.00f, 10, 0, 0, false, "1111"},
        {105, "Eyerusalem", "Manager", 13000.00f,   0.00f, 12, 0, 0, true,  "1234"}
    };
    cafe.staffCount = 5;
    for (int i = 0; i < cafe.staffCount; i++)
        cafe.staff[i] = people[i];
    // cafe totals, worked out from the items sold above
    cafe.stats.revenue = 0;
    for (int i = 0; i < cafe.inventoryCount; i++)
        cafe.stats.revenue += cafe.inventory[i].sold * cafe.inventory[i].price;
    cafe.stats.vatCollected = cafe.stats.revenue * cafe.config.vatRate / 100;
    cafe.stats.billsClosed = 40;
    // one table that is already open: Table 3, served by Selam
    cafe.tables[2].open = true;
    cafe.tables[2].waiterId = 101;
    cafe.tables[2].lineCount = 2;
    cafe.tables[2].lines[0].itemid = 101;
    cafe.tables[2].lines[0].qty = 2;
    cafe.tables[2].lines[1].itemid = 103;
    cafe.tables[2].lines[1].qty = 1;
    // one customer order already waiting for Dawit, so the waiter screen has something to show
    cafe.pending[0].tableNo = 5;
    cafe.pending[0].waiterId = 102;
    cafe.pending[0].status = 0;
    cafe.pending[0].lineCount = 2;
    cafe.pending[0].lines[0].itemid = 104;
    cafe.pending[0].lines[0].qty = 2;
    cafe.pending[0].lines[1].itemid = 106;
    cafe.pending[0].lines[1].qty = 1;
    cafe.pendingCount = 1;
}
int main() {
    // every registered cafe has its own menu, staff, tables and orders
    // (static: this is a lot of data, so it is kept outside the stack)
    static Cafe cafes[MAX_CAFES];
    int cafeCount = 0;
    cout << fixed << setprecision(2);         
    if (LOAD_MOCK_DATA)
    {
        loadMockData(cafes[0]);
        cafeCount = 1;
    }
    int choice;
    do
    {
        // welcome screen: customers and staff go in through different doors
        printHeader("Welcome to the Cafe System");
        cout << "1. Customer (scan the table QR code)" << endl;
        cout << "2. Staff (manager or waiter)" << endl;
        cout << "3. Exit program" << endl;

        choice = readInt();

        if (choice == 1)
        {
            // customer door: the QR code on the table tells us the cafe and the table,
            // so there is nothing to choose and no sign in. This page is given only the cafe's
            // menu, tables and orders; it never shows staff accounts, PINs or salaries.
            int ci = -1, tableNo = 0;

            if (scanQrCode(cafes, cafeCount, ci, tableNo))
            {
                Cafe &c = cafes[ci];
                handleCustomer(c.config.cafeName, tableNo, c.tables, c.config.tableCount, c.config.vatRate,
                               c.inventory, c.inventoryCount, c.staff, c.staffCount, c.pending, c.pendingCount);
            }
        }
        else if (choice == 2)
        {
            // staff door: sign in, register a new cafe, or join a cafe, then open the main menu
            int ci = -1, staffId = 0;

            if (staffEntranceScreen(cafes, cafeCount, ci, staffId))
            {
                Cafe &c = cafes[ci];
                staffSession(c.config, staffId, c.tables, c.inventory, c.inventoryCount,
                             c.staff, c.staffCount, c.stats, c.pending, c.pendingCount);
            }
        }
        else if (choice != 3)
        {
            cout << "Invalid choice! Try again." << endl;
        }
    } while (choice != 3);

    cout << "Goodbye." << endl;
    return 0;
}

// the main menu for a signed-in manager or waiter; each role gets its own menu and dashboard
// config is passed by reference because the manager can change the table count in Settings
void staffSession(CafeConfig &config, int currentId, TableOrder tables[], InventoryItem inventory[], int &inventoryCount, Staff staff[], int &staffCount, CafeStats &stats, PendingOrder pending[], int &pendingCount)
{
    // what a menu number can mean (the numbers differ between manager and waiter)
    const int ACT_ORDERS = 1, ACT_STORE = 2, ACT_INVENTORY = 3, ACT_STAFF = 4,
              ACT_REPORTS = 5, ACT_SETTINGS = 6, ACT_EXIT = 7;

    int action;

    do
    {
        // the staff array can shift when someone is removed, so find the user again by ID
        int me = findStaff(staff, staffCount, currentId);
        if (me == -1) return;
        bool isManager = (staff[me].role == "Manager");

        // numbers shown on the dashboard
        int openTables = 0;
        for (int i = 0; i < config.tableCount; i++)
            if (tables[i].lineCount > 0) openTables++;

        if (isManager)
        {
            // manager dashboard: the state of the whole cafe
            int present = 0, lowStock = 0;
            for (int i = 0; i < staffCount; i++)
                if (staff[i].presentToday) present++;
            for (int i = 0; i < inventoryCount; i++)
                if (inventory[i].stock < 10) lowStock++;

            printHeader("MANAGER PANEL - " + config.cafeName);
            cout << "Signed in: " << staff[me].name << endl;
            cout << "Tables: " << config.tableCount << "   Open tables: " << openTables
                 << "   Staff present: " << present << "/" << staffCount
                 << "   Low stock: " << lowStock << endl;
            cout << "Sales so far (before VAT): " << stats.revenue << endl;
            cout << "Staff join code: " << config.joinCode << endl;
            printDivider();
            cout << "1. Store sales" << endl;
            cout << "2. Inventory" << endl;
            cout << "3. Staff" << endl;
            cout << "4. Reports" << endl;
            cout << "5. Settings" << endl;
            cout << "6. Exit" << endl;
        }
        else
        {
            // waiter dashboard: only this waiter's own numbers
            int myTables = 0, waiting = 0, toDeliver = 0;
            for (int i = 0; i < config.tableCount; i++)
                if (tables[i].lineCount > 0 && tables[i].waiterId == currentId) myTables++;
            for (int i = 0; i < pendingCount; i++)
            {
                if (pending[i].waiterId != currentId) continue;
                if (pending[i].status == 0) waiting++;
                else toDeliver++;
            }

            printHeader("WAITER PANEL - " + config.cafeName);
            cout << "Signed in: " << staff[me].name << endl;
            if (staff[me].presentToday)
                cout << "Today: Present" << endl;
            else
                cout << "Today: NOT marked present - ask the manager" << endl;
            cout << "My open tables: " << myTables
                 << "   New customer orders: " << waiting
                 << "   To deliver: " << toDeliver << endl;
            cout << "My sales this month: " << staff[me].totalSales << endl;
            printDivider();
            cout << "1. Cafe orders" << endl;
            cout << "2. Reports" << endl;
            cout << "3. Exit" << endl;
        }

        int choice = readInt();

        // turn the number the user typed into an action, using this role's menu
        action = 0;
        if (isManager)
        {
            if (choice == 1) action = ACT_STORE;
            else if (choice == 2) action = ACT_INVENTORY;
            else if (choice == 3) action = ACT_STAFF;
            else if (choice == 4) action = ACT_REPORTS;
            else if (choice == 5) action = ACT_SETTINGS;
            else if (choice == 6) action = ACT_EXIT;
        }
        else
        {
            if (choice == 1) action = ACT_ORDERS;
            else if (choice == 2) action = ACT_REPORTS;
            else if (choice == 3) action = ACT_EXIT;
        }

        if (action == ACT_ORDERS)
        {
            // waiter: take orders, bills, close tables, customer orders
            handleCafeOrders(tables, config.tableCount, config.vatRate, inventory, inventoryCount, staff, staffCount, me, stats, pending, pendingCount);
        }
        else if (action == ACT_STORE)
        {
            handleStoreSales();
        }
        else if (action == ACT_INVENTORY)
        {
            handleInventory(inventory, inventoryCount);
        }
        else if (action == ACT_STAFF)
        {
            handleStaff(staff, staffCount, currentId);
        }
        else if (action == ACT_REPORTS)
        {
            // the manager sees every report, a waiter sees only their own
            handleReports(staff, staffCount, me, tables, config.tableCount, inventory, inventoryCount, stats, config.vatRate);
        }
        else if (action == ACT_SETTINGS)
        {
            handleSettings(config, tables, pending, pendingCount);
        }
        else if (action == ACT_EXIT)
        {
            cout << "Signed out." << endl;
        }
        else
        {
            cout << "Invalid choice! Try again." << endl;
        }
    } while (action != ACT_EXIT);
}

// Settings menu (manager): table count, VAT rate, staff join code and the table QR codes
// customers see a new table count straight away, because they read it from the same settings
void handleSettings(CafeConfig &config, TableOrder tables[], PendingOrder pending[], int pendingCount)
{
    int sc;

    do
    {
        printHeader("Settings - " + config.cafeName);
        cout << "Tables: " << config.tableCount << "   VAT: " << config.vatRate << "%" << endl;
        cout << "Cafe code: " << config.cafeCode << "   Staff join code: " << config.joinCode << endl;
        printDivider();
        cout << "1. Change the table count" << endl;
        cout << "2. Change the VAT rate" << endl;
        cout << "3. Change the staff join code" << endl;
        cout << "4. Show the table QR codes" << endl;
        cout << "5. Back" << endl;

        sc = readInt();

        if (sc == 1)
        {
            // more tables: always fine. fewer tables: only if the tables that would disappear are unused
            int n;
            cout << "New table count (1-" << MAX_TABLES << "): ";
            n = readInt();

            if (n < 1 || n > MAX_TABLES)
            {
                cout << "Invalid table count." << endl;
            }
            else if (n == config.tableCount)
            {
                cout << "No change." << endl;
            }
            else
            {
                bool busy = false;
                for (int i = n; i < config.tableCount; i++)
                    if (tables[i].lineCount > 0) busy = true;
                for (int i = 0; i < pendingCount; i++)
                    if (pending[i].tableNo > n) busy = true;

                if (busy)
                {
                    cout << "Cannot reduce: a table that would be removed still has an order." << endl;
                }
                else
                {
                    config.tableCount = n;
                    cout << "Table count is now " << n << ". Customers can use the new tables right away." << endl;
                }
            }
        }
        else if (sc == 2)
        {
            float v;
            cout << "New VAT rate (0-100): ";
            v = readFloat();

            if (v < 0 || v > 100)
            {
                cout << "Invalid VAT rate." << endl;
            }
            else
            {
                config.vatRate = v;
                cout << "VAT rate is now " << v << "%." << endl;
            }
        }
        else if (sc == 3)
        {
            string code = readText("New join code (4-12 characters, no spaces): ");

            if (code.size() < 4 || code.size() > 12 || code.find(' ') != string::npos)
            {
                cout << "Invalid join code." << endl;
            }
            else
            {
                config.joinCode = code;
                cout << "Join code changed. Give the new code to new waiters." << endl;
            }
        }
        else if (sc == 4)
        {
            // the text inside each table's QR code; print them with any QR code generator
            printHeader("Table QR Codes");
            cout << "Each table's QR code holds: <cafe code>-<table number>" << endl;
            printDivider();
            for (int i = 1; i <= config.tableCount; i++)
                cout << "Table " << i << ": " << config.cafeCode << "-" << i << endl;
        }
        else if (sc == 5)
        {
            cout << "Returning to Main Menu" << endl;
        }
        else
        {
            cout << "Invalid choice! Try again." << endl;
        }
    } while (sc != 5);
}

// ---------- CUSTOMER SCREENS ----------
// A customer does not choose a cafe or a table: the QR code on the table holds both.
// These screens only show the menu, prices, the customer's own order and the first name
// of the waiter who will deliver it. They never show PINs, salaries or any staff data.

// the customer "scans" the QR code on their table
// in real life the phone camera reads the code and opens this page; in this program the
// customer types the text printed under the QR code. The text is: <cafe code>-<table number>
// returns true and fills cafeIndex and tableNo when the code is valid
bool scanQrCode(Cafe cafes[], int cafeCount, int &cafeIndex, int &tableNo)
{
    printHeader("Scan the QR Code");
    cout << "Scan the QR code on your table." << endl;
    cout << "(Here, type the code printed under it, for example CAFE1-5)" << endl;

    string code = readText("QR code (0 to cancel): ");
    if (code == "0") return false;

    // codes are not case sensitive
    for (size_t i = 0; i < code.size(); i++)
        code[i] = toupper((unsigned char)code[i]);

    // split the code at the last dash: cafe code before it, table number after it
    size_t dash = code.rfind('-');
    if (dash == string::npos || !onlyDigits(code.substr(dash + 1), 1, 3))
    {
        cout << "This QR code is not valid." << endl;
        return false;
    }

    string cafePart = code.substr(0, dash);
    int t = stoi(code.substr(dash + 1));

    for (int i = 0; i < cafeCount; i++)
    {
        if (cafes[i].config.cafeCode == cafePart)
        {
            if (t < 1 || t > cafes[i].config.tableCount)
            {
                cout << "This table does not exist." << endl;
                return false;
            }
            cafeIndex = i;
            tableNo = t;
            return true;
        }
    }

    cout << "This QR code is not valid." << endl;
    return false;
}

// shows the menu to a customer: only items that are in stock
void showCustomerMenu(InventoryItem inventory[], int inventoryCount)
{
    printHeader("Menu");
    cout << left << setw(6) << "ID" << setw(22) << "Item" << "Price" << endl;
    printDivider();

    int shown = 0;
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i].stock > 0)
        {
            cout << left << setw(6) << inventory[i].id << setw(22) << inventory[i].name
                 << inventory[i].price << endl;
            shown++;
        }
    }

    if (shown == 0)
        cout << "Nothing is available right now." << endl;
    cout << "(VAT is added on the bill)" << endl;
}

// lets a customer check what is happening with the order on their table
void showOrderStatus(int tableNo, TableOrder tables[], InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, PendingOrder pending[], int pendingCount, float vatRate)
{
    printHeader("Order Status - Table " + to_string(tableNo));

    // 1. an order was sent: either waiting for a waiter, or accepted and on its way
    for (int i = 0; i < pendingCount; i++)
    {
        if (pending[i].tableNo == tableNo)
        {
            if (pending[i].status == 0)
            {
                cout << "Your order was sent and is waiting for a waiter to accept it." << endl;
                return;
            }

            int w = findStaff(staff, staffCount, pending[i].waiterId);
            cout << "Your order was accepted. "
                 << (w == -1 ? string("A waiter") : staff[w].name) << " is bringing it to your table." << endl;
        }
    }

    // 2. the table has an order that a waiter accepted
    if (tables[tableNo - 1].lineCount > 0)
    {
        for (int i = 0; i < tables[tableNo - 1].lineCount; i++)
        {
            int k = findItem(inventory, inventoryCount, tables[tableNo - 1].lines[i].itemid);
            cout << left << setw(20) << inventory[k].name << "x" << tables[tableNo - 1].lines[i].qty << endl;
        }
        float sub = tableSubtotal(tables[tableNo - 1], inventory, inventoryCount);
        cout << "Total with VAT: " << sub * (1 + vatRate / 100) << endl;
        return;
    }

    // 3. nothing at all
    cout << "There is no order on this table." << endl;
}

// the customer builds an order for their table and sends it to the waiter who will deliver it
void placeCustomerOrder(int tableNo, TableOrder tables[], int tableCount, InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, PendingOrder pending[], int &pendingCount)
{
    printHeader("Place an Order");

    if (pendingCount >= MAX_PENDING)
    {
        cout << "Too many orders are waiting. Please call a waiter." << endl;
        return;
    }

    // one active order per table: wait until the last one has been delivered
    for (int i = 0; i < pendingCount; i++)
    {
        if (pending[i].tableNo == tableNo)
        {
            if (pending[i].status == 0)
                cout << "Your previous order is still waiting for a waiter." << endl;
            else
                cout << "Your previous order is on its way to your table." << endl;
            return;
        }
    }

    // assign the waiter who will deliver: a table that already has a waiter keeps that waiter,
    // otherwise the present waiter with the least work gets the order
    int wi = -1;
    if (tables[tableNo - 1].open)
    {
        wi = findStaff(staff, staffCount, tables[tableNo - 1].waiterId);
        if (wi != -1 && staff[wi].role != "Waiter")
            wi = -1;
    }
    if (wi == -1)
        wi = pickWaiter(staff, staffCount, tables, tableCount, pending, pendingCount);

    if (wi == -1)
    {
        cout << "No waiter is available right now. Please call the staff." << endl;
        return;
    }

    // the basket is the order being built; it is only stored when the customer sends it
    PendingOrder basket;
    basket.tableNo = tableNo;
    basket.waiterId = staff[wi].id;
    basket.status = 0;
    basket.lineCount = 0;

    int cc;
    bool sent = false;

    do
    {
        printHeader("Table " + to_string(tableNo) + " - your order");
        cout << "1. Add an item" << endl;
        cout << "2. View my order" << endl;
        cout << "3. Send order to the waiter" << endl;
        cout << "4. Cancel" << endl;

        cc = readInt();

        if (cc == 1)
        {
            // add an item: show the menu, then ask which item and how many
            showCustomerMenu(inventory, inventoryCount);

            int id, qty;
            cout << "Item ID: ";
            id = readInt();
            cout << "Quantity: ";
            qty = readInt();

            int idx = findItem(inventory, inventoryCount, id);

            if (idx == -1)
            {
                cout << "Unknown item ID." << endl;
            }
            else if (qty <= 0)
            {
                cout << "Quantity must be above 0." << endl;
            }
            else
            {
                // is the item already in the basket? then the quantities are added together
                int line = -1, inBasket = 0;
                for (int j = 0; j < basket.lineCount; j++)
                {
                    if (basket.lines[j].itemid == id)
                    {
                        line = j;
                        inBasket = basket.lines[j].qty;
                    }
                }

                if (qty + inBasket > inventory[idx].stock)
                {
                    cout << "Sorry, only " << inventory[idx].stock << " available." << endl;
                }
                else if (line != -1)
                {
                    basket.lines[line].qty += qty;
                    cout << "Item added." << endl;
                }
                else if (basket.lineCount >= MAX_LINES)
                {
                    cout << "Your order is full." << endl;
                }
                else
                {
                    basket.lines[basket.lineCount].itemid = id;
                    basket.lines[basket.lineCount].qty = qty;
                    basket.lineCount++;
                    cout << "Item added." << endl;
                }
            }
        }
        else if (cc == 2)
        {
            // view the basket with prices
            if (basket.lineCount == 0)
            {
                cout << "Your order is empty." << endl;
            }
            else
            {
                cout << left << setw(4) << "No" << setw(20) << "Item" << setw(6) << "Qty" << setw(10) << "Price" << "Total" << endl;
                for (int i = 0; i < basket.lineCount; i++)
                {
                    int k = findItem(inventory, inventoryCount, basket.lines[i].itemid);
                    cout << left << setw(4) << i + 1 << setw(20) << inventory[k].name
                         << setw(6) << basket.lines[i].qty << setw(10) << inventory[k].price
                         << inventory[k].price * basket.lines[i].qty << endl;
                }
                printDivider();
                cout << "Subtotal: " << linesSubtotal(basket.lines, basket.lineCount, inventory, inventoryCount)
                     << " (VAT is added on the bill)" << endl;
            }
        }
        else if (cc == 3)
        {
            // send: store the order in the list for the assigned waiter
            if (basket.lineCount == 0)
            {
                cout << "Your order is empty. Add an item first." << endl;
            }
            else
            {
                pending[pendingCount] = basket;
                pendingCount++;
                sent = true;
                cout << "Your order was sent. " << staff[wi].name
                     << " is your waiter and will bring it to Table " << tableNo << "." << endl;
            }
        }
        else if (cc == 4)
        {
            cout << "Order cancelled." << endl;
        }
        else
        {
            cout << "Invalid choice! Try again." << endl;
        }
    } while (cc != 4 && !sent);
}

// the customer page for one table of one cafe: no account needed, the QR code already
// told us which cafe and which table this is
void handleCustomer(const string &cafeName, int tableNo, TableOrder tables[], int tableCount, float vatRate, InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, PendingOrder pending[], int &pendingCount)
{
    int choice;

    do
    {
        printHeader(cafeName + " - Table " + to_string(tableNo));
        cout << "Welcome! You can order from your table." << endl;
        printDivider();
        cout << "1. View the menu" << endl;
        cout << "2. Place an order" << endl;
        cout << "3. Check my order" << endl;
        cout << "4. Done" << endl;

        choice = readInt();

        if (choice == 1)
        {
            // see what is available and the prices
            showCustomerMenu(inventory, inventoryCount);
        }
        else if (choice == 2)
        {
            // build an order and send it to the assigned waiter
            placeCustomerOrder(tableNo, tables, tableCount, inventory, inventoryCount, staff, staffCount, pending, pendingCount);
        }
        else if (choice == 3)
        {
            // is the order waiting, on its way, or already served?
            showOrderStatus(tableNo, tables, inventory, inventoryCount, staff, staffCount, pending, pendingCount, vatRate);
        }
        else if (choice == 4)
        {
            cout << "Thank you!" << endl;
        }
        else
        {
            cout << "Invalid choice! Try again." << endl;
        }
    } while (choice != 4);
}

// ---------- WAITER: CUSTOMER ORDERS AND DELIVERY ----------

// the waiter's customer orders: accept or reject new ones, and mark accepted ones as delivered
// an order's life: status 0 (new, waiting for the waiter) -> status 1 (accepted, to deliver) -> delivered (removed)
void handlePendingOrders(TableOrder tables[], int tableCount, InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, int me, PendingOrder pending[], int &pendingCount)
{
    const Staff &user = staff[me];

    printHeader("Customer Orders");

    // a waiter sees only the orders assigned to them
    int shown[MAX_PENDING];
    int shownCount = 0;
    for (int i = 0; i < pendingCount; i++)
        if (pending[i].waiterId == user.id)
            shown[shownCount++] = i;

    if (shownCount == 0)
    {
        cout << "No customer orders for you right now." << endl;
        return;
    }

    for (int s = 0; s < shownCount; s++)
    {
        PendingOrder &po = pending[shown[s]];

        cout << s + 1 << ". Table " << po.tableNo << " - "
             << (po.status == 0 ? "NEW: accept or reject" : "ACCEPTED: deliver to the table") << endl;
        for (int j = 0; j < po.lineCount; j++)
        {
            int k = findItem(inventory, inventoryCount, po.lines[j].itemid);
            cout << "     " << left << setw(20) << inventory[k].name << "x" << po.lines[j].qty << endl;
        }
        cout << "     Subtotal: " << linesSubtotal(po.lines, po.lineCount, inventory, inventoryCount) << endl;
    }

    int n;
    cout << "Order number to handle (0 to go back): ";
    n = readInt();

    if (n == 0) return;
    if (n < 1 || n > shownCount)
    {
        cout << "Invalid order number." << endl;
        return;
    }

    int pi = shown[n - 1];
    int option;

    // an accepted order: the waiter brings it to the table, then marks it delivered
    if (pending[pi].status == 1)
    {
        cout << "1. Mark as delivered \n";
        cout << "2. Back \n";
        cout << "Enter your choice: \n";
        option = readInt();

        if (option == 1)
        {
            int tableNo = pending[pi].tableNo;
            for (int i = pi; i < pendingCount - 1; i++)
                pending[i] = pending[i + 1];
            pendingCount--;
            cout << "Order delivered to Table " << tableNo << "." << endl;
        }
        else
        {
            cout << "No changes made." << endl;
        }
        return;
    }

    // a new order: accept it (it goes onto the table's order) or reject it
    cout << "1. Accept (add to the table) \n";
    cout << "2. Reject \n";
    cout << "3. Back \n";
    cout << "Enter your choice: \n";
    option = readInt();

    if (option == 1)
    {
        PendingOrder &po = pending[pi];
        TableOrder *table = &tables[po.tableNo - 1];

        // which waiter serves this table?
        int wi;
        if (table->open)
            wi = findStaff(staff, staffCount, table->waiterId);
        else
            wi = findStaff(staff, staffCount, po.waiterId);
        if (wi == -1)
            wi = pickWaiter(staff, staffCount, tables, tableCount, pending, pendingCount);

        if (wi == -1)
        {
            cout << "No waiter is available. Cannot accept now." << endl;
        }
        else if (staff[wi].id != user.id)
        {
            // the table now belongs to someone else: pass the order on
            po.waiterId = staff[wi].id;
            cout << "Table " << po.tableNo << " is now served by " << staff[wi].name
                 << ". The order was passed to them." << endl;
        }
        else
        {
            bool ok = true;

            // 1. enough stock for every line?
            for (int i = 0; i < po.lineCount; i++)
            {
                int idx = findItem(inventory, inventoryCount, po.lines[i].itemid);
                if (idx == -1 || po.lines[i].qty > inventory[idx].stock)
                {
                    if (idx == -1)
                        cout << "Unknown item in the order." << endl;
                    else
                        cout << "Not enough stock for " << inventory[idx].name
                             << " (only " << inventory[idx].stock << " left). Reject the order or ask the customer to change it." << endl;
                    ok = false;
                    break;
                }
            }

            // 2. room on the table for the new lines?
            if (ok)
            {
                int newLines = 0;
                for (int i = 0; i < po.lineCount; i++)
                {
                    bool exists = false;
                    if (table->open)
                        for (int j = 0; j < table->lineCount; j++)
                            if (table->lines[j].itemid == po.lines[i].itemid)
                                exists = true;
                    if (!exists) newLines++;
                }
                int used = table->open ? table->lineCount : 0;
                if (used + newLines > MAX_LINES)
                {
                    cout << "The table order is full." << endl;
                    ok = false;
                }
            }

            // 3. add the items to the table's order and take them out of stock
            if (ok)
            {
                if (!table->open)
                {
                    table->open = true;
                    table->lineCount = 0;
                }
                table->waiterId = staff[wi].id;

                for (int i = 0; i < po.lineCount; i++)
                {
                    int idx = findItem(inventory, inventoryCount, po.lines[i].itemid);
                    inventory[idx].stock -= po.lines[i].qty;

                    bool found = false;
                    for (int j = 0; j < table->lineCount; j++)
                    {
                        if (table->lines[j].itemid == po.lines[i].itemid)
                        {
                            table->lines[j].qty += po.lines[i].qty;
                            found = true;
                        }
                    }
                    if (!found)
                    {
                        table->lines[table->lineCount].itemid = po.lines[i].itemid;
                        table->lines[table->lineCount].qty = po.lines[i].qty;
                        table->lineCount++;
                    }
                }

                // the order stays in the list as "accepted" until the waiter has delivered it
                po.status = 1;
                cout << "Order accepted and added to Table " << po.tableNo
                     << ". Deliver it to the table, then mark it as delivered." << endl;
            }
        }
    }
    else if (option == 2)
    {
        int tableNo = pending[pi].tableNo;
        for (int i = pi; i < pendingCount - 1; i++)
            pending[i] = pending[i + 1];
        pendingCount--;
        cout << "Order for Table " << tableNo << " rejected." << endl;
    }
    else
    {
        cout << "No changes made." << endl;
    }
}

// Cafe orders menu (waiter): take orders, remove items, print bills,
// close tables and handle customer orders
void handleCafeOrders(TableOrder tables[], int tableCount, float vatRate, InventoryItem inventory[], int inventoryCount, Staff staff[], int staffCount, int me, CafeStats &stats, PendingOrder pending[], int &pendingCount) {
    int choice1;
    const Staff &user = staff[me];

    do
    {
        int waiting = 0, toDeliver = 0;
        for (int i = 0; i < pendingCount; i++)
        {
            if (pending[i].waiterId != user.id) continue;
            if (pending[i].status == 0) waiting++;
            else toDeliver++;
        }

        printHeader("Orders");
        if (waiting > 0 || toDeliver > 0)
            cout << "New customer orders: " << waiting << "   To deliver: " << toDeliver << endl;
        cout << "1. Take an order \n";
        cout << "2. Remove order item \n";
        cout << "3. Print a bill \n";
        cout << "4. Close the table \n";
        cout << "5. Customer orders and delivery \n";
        cout << "6. Exit \n";
        cout << "Enter your choice: " << endl;

        choice1 = readInt();

        // 1. Take an order: pick a table, then add items from the menu
        if (choice1 == 1){
            printHeader("customer orders");

            int t; // t is table
            cout << "Table number (1-" << tableCount << "): \n";
            t = readInt();

            if (t < 1 || t > tableCount){
                cout << "Invalid table." << endl;
            } else {
                TableOrder *table = &tables[t - 1];
                char more;
                bool proceed = true;

                if (!table->open){
                    // closed table: decide which waiter serves it, then start a NEW order
                    int waiterId = 0;

                    if (!user.presentToday){
                        cout << "You are not marked present today. Ask the manager. \n";
                        proceed = false;
                    } else {
                        waiterId = user.id;
                    }

                    if (proceed){
                        table->lineCount = 0;
                        table->open = true;
                        table->waiterId = waiterId;
                        cout << "Table " << t << " is free. Starting a new order." << endl;
                    }
                }
                else {
                    if (!canAccessTable(*table, user)){
                        cout << "This table belongs to another waiter. \n";
                        proceed = false;
                    }
                    else {
                        // open table: show the order, then ask what to do
                        cout << "Table " << t << " already has an order:" << endl;
                        for (int i = 0; i < table->lineCount; i++){
                            int k = findItem(inventory, inventoryCount, table->lines[i].itemid);
                            cout << i + 1 << ". " << left << setw(20) << inventory[k].name
                                 << "x" << table->lines[i].qty << endl;
                        }

                        int act;
                        cout << "1. Add to this order \n";
                        cout << "2. Wrong table, go back \n";
                        cout << "Enter your choice: " << endl;
                        act = readInt();

                        if (act != 1){
                            proceed = false;
                            cout << "No changes made." << endl;
                        }
                    }
                }

                if (proceed){
                    do {
                        cout << left << setw(6) << "ID" << setw(20) << "Item" << setw(8) << "Stock" << "Price" << endl;

                        for (int i = 0; i < inventoryCount; i++)
                            cout << left << setw(6) << inventory[i].id << setw(20) << inventory[i].name
                                 << setw(8) << inventory[i].stock << inventory[i].price << endl;

                        int id, qty;
                        cout << "Item ID: ";
                        id = readInt();
                        cout << "Quantity: ";
                        qty = readInt();

                        int idx = findItem(inventory, inventoryCount, id);

                        if (idx == -1)
                            cout << "Unknown item ID. \n";
                        else if (qty <= 0)
                            cout << "Quantity must be above 0. \n";
                        else if (qty > inventory[idx].stock)
                            cout << "Only " << inventory[idx].stock << " left. \n";
                        else {
                            bool found = false;

                            // 1. same item already on this table: add to its quantity
                            for (int j = 0; j < table->lineCount; j++){
                                if (table->lines[j].itemid == id){
                                    table->lines[j].qty += qty;
                                    found = true;
                                }
                            }

                            // 2. new item: add a new line
                            if (!found){
                                if (table->lineCount >= MAX_LINES){
                                    cout << "Order is full. \n";
                                    goto skipAdd;
                                }
                                table->lines[table->lineCount].itemid = id;
                                table->lines[table->lineCount].qty = qty;
                                table->lineCount++;
                            }

                            inventory[idx].stock -= qty;
                            cout << "Item added. \n";
                        }
                        skipAdd:
                        cout << "Add another item? (y/n): \n";
                        cin >> more;
                    } while (more == 'y' || more == 'Y');

                    // table with no accepted items must not stay open
                    if (table->lineCount == 0){
                        table->open = false;
                        table->waiterId = 0;
                    }

                    cout << "---- Table " << t << " ----" << endl;
                    for (int i = 0; i < table->lineCount; i++){
                        int k = findItem(inventory, inventoryCount, table->lines[i].itemid);
                        cout << left << setw(20) << inventory[k].name << "x" << setw(4) << table->lines[i].qty << endl;
                    }
                }
            }
        }
        // 2. Remove order item: stock goes back when an item or the whole order is removed
        else if (choice1 == 2){
            printHeader("Order item to remove");

            // shows the orders this user is allowed to see
            for (int i = 0; i < tableCount; i++) {
                if (tables[i].lineCount > 0 && canAccessTable(tables[i], user))
                    printTableOrder(tables[i], i + 1, inventory, inventoryCount, staff, staffCount);
            }

            int tr; // table to remove from
            cout << "Table number (1-" << tableCount << "): " << endl;
            tr = readInt();

            if (tr < 1 || tr > tableCount){
                cout << "Invalid table." << endl;
            }
            else if (tables[tr - 1].lineCount == 0){
                cout << "No order on this table." << endl;
            }
            else if (!canAccessTable(tables[tr - 1], user)){
                cout << "This table belongs to another waiter." << endl;
            }
            else {
                TableOrder *table = &tables[tr - 1];

                cout << "---- Table " << tr << " ----" << endl;
                for (int i = 0; i < table->lineCount; i++){
                    int k = findItem(inventory, inventoryCount, table->lines[i].itemid);
                    cout << i + 1 << ". " << left << setw(20) << inventory[k].name << "x" << table->lines[i].qty << endl;
                }

                int option;
                cout << "1. Remove the whole table order \n";
                cout << "2. Remove one item \n";
                cout << "3. Cancel \n";
                cout << "Enter your choice: " << endl;
                option = readInt();

                if (option == 1){
                    for (int i = 0; i < table->lineCount; i++){
                        int k = findItem(inventory, inventoryCount, table->lines[i].itemid);
                        inventory[k].stock += table->lines[i].qty;   // give stock back
                    }
                    table->lineCount = 0;
                    table->open = false;
                    table->waiterId = 0;
                    cout << "Table " << tr << " order removed." << endl;
                }
                else if (option == 2){
                    int line, removeQty;
                    cout << "Item number to remove: ";
                    line = readInt();

                    if (line < 1 || line > table->lineCount){
                        cout << "Invalid item number." << endl;
                    }
                    else {
                        OrderLine *ol = &table->lines[line - 1]; // points to one line of the order
                        cout << "Quantity to remove (1-" << ol->qty << "): ";
                        removeQty = readInt();

                        if (removeQty < 1 || removeQty > ol->qty){
                            cout << "Invalid quantity." << endl;
                        }
                        else {
                            int k = findItem(inventory, inventoryCount, ol->itemid);
                            inventory[k].stock += removeQty;   // give stock back
                            ol->qty -= removeQty;

                            if (ol->qty == 0){
                                // close the gap: shift later lines left
                                for (int i = line - 1; i < table->lineCount - 1; i++)
                                    table->lines[i] = table->lines[i + 1];
                                table->lineCount--;
                            }
                            if (table->lineCount == 0){
                                table->open = false;
                                table->waiterId = 0;
                            }

                            cout << "Item removed." << endl;
                        }
                    }
                }
                else {
                    cout << "Cancelled." << endl;
                }
            }
        }
        // 3. Print a bill: items, subtotal, VAT and total for one table
        else if (choice1 == 3){
            printHeader("Bills");

            for (int i = 0; i < tableCount; i++) {
                if (tables[i].lineCount > 0 && canAccessTable(tables[i], user))
                    printTableOrder(tables[i], i + 1, inventory, inventoryCount, staff, staffCount);
            }

            int tb; // table to bill
            cout << "Table number (1-" << tableCount << "): " << endl;
            tb = readInt();

            if (tb < 1 || tb > tableCount){
                cout << "Invalid table. \n";
            }
            else if (tables[tb - 1].lineCount == 0){
                cout << "No order on this table." << endl;
            }
            else if (!canAccessTable(tables[tb - 1], user)){
                cout << "This table belongs to another waiter." << endl;
            }
            else {
                TableOrder *table = &tables[tb - 1];
                float subtotal = 0;

                cout << "---- Table " << tb << " ----" << endl;
                cout << left << setw(4) << "No" << setw(20) << "Item" << setw(6) << "Qty" << setw(10) << "Price" << "Total" << endl;

                for (int i = 0; i < table->lineCount; i++){
                    int k = findItem(inventory, inventoryCount, table->lines[i].itemid);
                    float lineTotal = inventory[k].price * table->lines[i].qty;
                    subtotal += lineTotal;

                    cout << left << setw(4) << i + 1 << setw(20) << inventory[k].name
                         << setw(6) << table->lines[i].qty
                         << setw(10) << inventory[k].price << lineTotal << endl;
                }

                float vat = subtotal * vatRate / 100;
                printDivider();
                cout << "Subtotal: " << subtotal << endl;
                cout << "VAT: " << vat << endl;
                cout << "Total: " << subtotal + vat << endl;
            }
        }
        // 4. Close the table: the customer has paid, so record the sale and free the table
        else if (choice1 == 4){
            printHeader("Close table");

            for (int i = 0; i < tableCount; i++) {
                if (tables[i].lineCount > 0 && canAccessTable(tables[i], user))
                    printTableOrder(tables[i], i + 1, inventory, inventoryCount, staff, staffCount);
            }

            int tc; // table that has paid and is now free for a new order
            cout << "Table number (1-" << tableCount << "): " << endl;
            tc = readInt();

            if (tc < 1 || tc > tableCount){
                cout << "Invalid table. \n";
            }
            else if (tables[tc - 1].lineCount == 0){
                cout << "No order on this table. \n";
            }
            else if (!canAccessTable(tables[tc - 1], user)){
                cout << "This table belongs to another waiter. \n";
            }
            else {
                char confirm;
                cout << "Confirm payment has been received for table " << tc << "? (y/n): \n";
                cin >> confirm;

                if (confirm == 'y' || confirm == 'Y'){
                    TableOrder *table = &tables[tc - 1];

                    // the bill is now paid: record it in the cafe totals,
                    // the waiter's sales and the items-sold counters
                    float subtotal = tableSubtotal(*table, inventory, inventoryCount);

                    stats.revenue += subtotal;
                    stats.vatCollected += subtotal * vatRate / 100;
                    stats.billsClosed++;

                    int w = findStaff(staff, staffCount, table->waiterId);
                    if (w != -1)
                        staff[w].totalSales += subtotal;

                    for (int i = 0; i < table->lineCount; i++){
                        int k = findItem(inventory, inventoryCount, table->lines[i].itemid);
                        inventory[k].sold += table->lines[i].qty;
                    }

                    table->lineCount = 0;
                    table->open = false;
                    table->waiterId = 0;
                    cout << "Table " << tc << " is now free. Sales recorded." << endl;
                }
                else {
                    cout << "Table not closed." << endl;
                }
            }
        }
        // 5. Customer orders: orders sent by customers, waiting for this waiter
        else if (choice1 == 5){
            handlePendingOrders(tables, tableCount, inventory, inventoryCount, staff, staffCount, me, pending, pendingCount);
        }
        // 6. Exit: back to the main menu
        else if (choice1 == 6){
            cout << "Returning to Main Menu" << endl;
        }
        else {
            cout << "Invalid choice! Try again." << endl;
        }

    } while (choice1 != 6);
}

// Store sales (manager): not built yet
void handleStoreSales() {

}

// Reports menu: the manager sees every report, a waiter sees only their own
void handleReports(Staff staff[], int staffCount, int me, TableOrder tables[], int tableCount, InventoryItem inventory[], int inventoryCount, const CafeStats &stats, float vatRate) {

    // a waiter only sees their own report
    if (staff[me].role == "Waiter")
    {
        showMyReport(staff, staffCount, me, tables, tableCount, inventory, inventoryCount, vatRate);
        return;
    }

    int rc;

    do
    {
        printHeader("Reports");
        cout << "1. Sales summary \n";
        cout << "2. Sales per waiter \n";
        cout << "3. Open tables \n";
        cout << "4. Attendance \n";
        cout << "5. Inventory \n";
        cout << "6. Payroll summary \n";
        cout << "7. Back \n";
        cout << "Enter your choice: \n";

        rc = readInt();

        // 1. Sales summary
        if (rc == 1)
        {
            showSalesSummary(stats, tables, tableCount, inventory, inventoryCount, vatRate);
        }
        // 2. Sales per waiter
        else if (rc == 2)
        {
            showWaiterSales(staff, staffCount, tables, tableCount, inventory, inventoryCount);
        }
        // 3. Open tables
        else if (rc == 3)
        {
            showOpenTables(tables, tableCount, inventory, inventoryCount, staff, staffCount, vatRate);
        }
        // 4. Attendance
        else if (rc == 4)
        {
            printHeader("Attendance Report");
            printAttendance(staff, staffCount);
        }
        // 5. Inventory
        else if (rc == 5)
        {
            showInventoryReport(inventory, inventoryCount);
        }
        // 6. Payroll summary
        else if (rc == 6)
        {
            showPayrollSummary(staff, staffCount);
        }
        // 7. Back to the main menu
        else if (rc == 7)
        {
            cout << "Returning to Main Menu" << endl;
        }
        else
        {
            cout << "Invalid choice! Try again." << endl;
        }
    } while (rc != 7);
}

// Inventory menu (manager): view, restock, low stock and add items
void handleInventory(InventoryItem inventory[], int &inventoryCount) {
    int choice3;

    do
    {
        printHeader("Inventory Management");
        cout << "1. View Inventory \n";
        cout << "2. Restock Inventory \n";
        cout << "3. Low Stock \n";
        cout << "4. Add new item \n";
        cout << "5. Exit \n";
        cout << "Enter your choice: \n";

        choice3 = readInt();

        // 1. View every item with its stock and price
        if (choice3 == 1)
        {
            printHeader("View Inventory");
            cout << left << setw(6) << "ID" << setw(20) << "Item" << setw(8) << "Stock" << "Price" << endl;

            for (int i = 0; i < inventoryCount; i++)
            {
                cout << left << setw(6) << inventory[i].id << setw(20) << inventory[i].name
                     << setw(8) << inventory[i].stock << inventory[i].price << endl;
            }
        }
        // 2. Restock: add units to an existing item
        else if (choice3 == 2)
        {
            printHeader("Restock Inventory");
            int id, amount;
            cout << "Enter item ID: \n";
            id = readInt();
            cout << "Enter amount to add: \n";
            amount = readInt();

            int k = findItem(inventory, inventoryCount, id);

            if (k != -1)
            {
                if (amount > 0)
                {
                    inventory[k].stock += amount;
                    cout << "Inventory restocked successfully." << endl;
                }
                else
                {
                    cout << "Amount must be greater than zero." << endl;
                }
            }
            else
            {
                cout << "Invalid item ID." << endl;
            }
        }
        // 3. Low stock: items with fewer than 10 units
        else if (choice3 == 3)
        {
            printHeader("Low Stock");
            for (int i = 0; i < inventoryCount; i++)
            {
                if (inventory[i].stock < 10)
                    cout << inventory[i].name << " - only " << inventory[i].stock << " left" << endl;
            }
        }
        // 4. Add a new item to the menu
        else if (choice3 == 4){
            printHeader("Add new item");
            if (inventoryCount >= MAX_ITEMS)
            {
                cout << "Inventory is full." << endl;
            }
            else
            {
                InventoryItem newItem;

                cout << "Enter item ID: ";
                newItem.id = readInt();

                if (findItem(inventory, inventoryCount, newItem.id) != -1)
                {
                    cout << "ID already exists." << endl;
                }
                else
                {
                    cout << "Enter item name: ";
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    getline(cin, newItem.name);

                    cout << "Enter stock: ";
                    cin >> newItem.stock;
                    cout << "Enter price: ";
                    cin >> newItem.price;

                    if (newItem.stock < 0 || newItem.price <= 0)
                    {
                        cout << "Stock must be 0 or more and price above 0." << endl;
                    }
                    else
                    {
                        newItem.sold = 0;
                        inventory[inventoryCount] = newItem;
                        inventoryCount++;   // main sees this because of &
                        cout << "Item added successfully." << endl;
                    }
                }
            }
        }
        // 5. Exit: back to the main menu
        else if (choice3 == 5){
            cout << "Returning to Main Menu" << endl;
        }
        else {
            cout << "Invalid choice! Try again." << endl;
        }
    } while (choice3 != 5);
}

// Staff menu (manager): add and remove staff, sales, attendance and payroll
void handleStaff(Staff staff[], int &staffCount, int currentId) {

    int choice4;
    do
    {
        printHeader("Staff");
        cout << "1. Add Staff \n";
        cout << "2. View staff \n";
        cout << "3. Remove staff \n";
        cout << "4. Sales per waiter \n";
        cout << "5. Attendance \n";
        cout << "6. Payroll \n";
        cout << "7. Search \n";
        cout << "8. Exit \n";
        cout << "Enter your choice: \n";

        choice4 = readInt();

        // 1. Add staff: the manager creates an account with a first PIN
        if (choice4 == 1){
            printHeader("Add Staff");

            if (staffCount >= MAX_STAFF)
            {
                cout << "Staff list is full." << endl;
            }
            else
            {
                Staff newStaff;
                cout << "Enter staff ID: ";
                newStaff.id = readInt();

                bool duplicate = false;
                for (int i = 0; i < staffCount; i++)
                {
                    if (staff[i].id == newStaff.id)
                    {
                        duplicate = true;
                        break;
                    }
                }

                if (newStaff.id <= 0)
                {
                    cout << "ID must be above 0." << endl;
                }
                else if (duplicate)
                {
                    cout << "Staff ID already exists." << endl;
                }
                else
                {
                    cout << "Enter staff name: ";
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    getline(cin, newStaff.name);

                    int roleChoice;
                    cout << "1. Waiter \n";
                    cout << "2. Manager \n";
                    cout << "Enter staff role: ";
                    roleChoice = readInt();

                    if (roleChoice != 1 && roleChoice != 2)
                    {
                        cout << "Invalid role." << endl;
                    }
                    else
                    {
                        newStaff.role = (roleChoice == 1) ? "Waiter" : "Manager";

                        cout << "Enter salary: ";
                        cin >> newStaff.salary;

                        if (newStaff.salary <= 0)
                        {
                            cout << "Salary must be above 0." << endl;
                        }
                        else
                        {
                            // the manager sets a first PIN; the staff member uses it to sign in
                            newStaff.pin = readText("Enter a PIN for this staff (4-6 digits): ");

                            if (!onlyDigits(newStaff.pin, 4, 6))
                            {
                                cout << "A PIN must be 4 to 6 digits." << endl;
                            }
                            else
                            {
                                newStaff.totalSales = 0;
                                newStaff.daysWorked = 0;
                                newStaff.damageDeduction = 0;
                                newStaff.disciplinaryDeduction = 0;
                                newStaff.presentToday = false;
                                staff[staffCount] = newStaff;
                                staffCount++;
                                cout << "Staff added successfully." << endl;
                            }
                        }
                    }
                }
            }
        }
        // 2. View every staff member
        else if (choice4 == 2 ){
            printHeader("View staff");
            cout << left << setw(6) << "ID" << setw(15) << "NAME" << setw(12) << "ROLE" << setw(12) << "SALARY" << setw(14) << "TOTALSALES" << "DAYSWORKED" << endl;
            for (int i = 0; i < staffCount; i++){
                cout << left <<setw(6) << staff[i].id << setw(15) << staff[i].name << setw(12) << staff[i].role << setw(12) << staff[i].salary << setw(14) << staff[i].totalSales << staff[i].daysWorked << endl;
            }
        }
        // 3. Remove staff (the signed-in manager cannot remove themselves)
        else if (choice4 == 3){
            printHeader("Remove staff");
            cout << left << setw(6) << "ID" << setw(15) << "NAME" << setw(12) << "ROLE" << setw(12) << "SALARY" << setw(14) << "TOTALSALES" << "DAYSWORKED" << endl;
            for (int i = 0; i < staffCount; i++){
                cout << left <<setw(6) << staff[i].id << setw(15) << staff[i].name << setw(12) << staff[i].role << setw(12) << staff[i].salary << setw(14) << staff[i].totalSales << staff[i].daysWorked << endl;
            }
            if ( staffCount == 0){
                cout << "No staff to remove. " << endl;
            }
            else {
                int removeId;
                cout << "Enter ID of staff to remove: ";
                removeId = readInt();

                int idx = -1;
                for (int i = 0; i < staffCount; i++){
                    if (staff[i].id == removeId)
                    {
                        idx = i;
                        break;
                    }
                }
                if (idx == -1)
                {
                    cout << "Staff Id not found." << endl;
                }
                else if (staff[idx].id == currentId)
                {
                    cout << "You cannot remove the user who is logged in." << endl;
                }
                else
                {
                    char confirm;
                    cout << "Remove " << staff[idx].name << "(" <<staff[idx].role << ")? (y/n): ";
                    cin >> confirm;

                    if (confirm == 'y' || confirm == 'Y')
                    {
                        for(int i = idx; i < staffCount - 1; i++)
                            staff[i] = staff[i + 1];

                        staffCount--;
                        cout << "Staff removed successfully." << endl;
                    }
                    else
                    {
                        cout << "Removal cancelled." << endl;
                    }
                }
            }
        }
        // 4. Sales per waiter (sales are added automatically when a table is paid)
        else if (choice4 == 4){
            printHeader("Sales per waiter");
            cout << "(sales are added automatically when a table is paid)" << endl;
            cout << left << setw(6) << "ID" << setw(14) << "NAME" << setw(14) << "SALES" << "COMMISSION" << endl;

            bool any = false;
            for (int i = 0; i < staffCount; i++){
                if (staff[i].role == "Waiter"){
                    any = true;
                    PayResult p = calculatePay(staff[i]);
                    cout << left << setw(6) << staff[i].id << setw(14) << staff[i].name
                         << setw(14) << staff[i].totalSales << p.commission << endl;
                }
            }
            if (!any) cout << "No waiters." << endl;
        }
        // 5. Attendance: mark who is present today (needed before a waiter can take orders)
        else if (choice4 == 5){
            int ac;
            do
            {
                printHeader("Attendance");
                cout << "1. Mark present today \n";
                cout << "2. Undo present (marked by mistake) \n";
                cout << "3. View attendance \n";
                cout << "4. Start a new day (everyone absent) \n";
                cout << "5. Back \n";
                cout << "Enter your choice: \n";
                ac = readInt();
                // 1. Mark present: counts one more day worked
                if (ac == 1)
                {
                    int id;
                    cout << "Enter staff ID: ";
                    id = readInt();
                    int k = findStaff(staff, staffCount, id);

                    if (k == -1)
                        cout << "Staff ID not found." << endl;
                    else if (staff[k].presentToday)
                        cout << staff[k].name << " is already marked present today." << endl;
                    else if (staff[k].daysWorked >= WORKING_DAYS)
                        cout << "Already at the maximum of " << WORKING_DAYS << " days." << endl;
                    else
                    {
                        staff[k].presentToday = true;
                        staff[k].daysWorked++;
                        cout << staff[k].name << " marked present. Days worked: " << staff[k].daysWorked << endl;
                    }
                }
                // 2. Undo present: for a mistake, takes the day back
                else if (ac == 2)
                {
                    int id;
                    cout << "Enter staff ID: ";
                    id = readInt();
                    int k = findStaff(staff, staffCount, id);

                    if (k == -1)
                        cout << "Staff ID not found." << endl;
                    else if (!staff[k].presentToday)
                        cout << staff[k].name << " is not marked present today." << endl;
                    else
                    {
                        staff[k].presentToday = false;
                        staff[k].daysWorked--;
                        cout << "Attendance undone for " << staff[k].name << ". Days worked: " << staff[k].daysWorked << endl;
                    }
                }
                // 3. View today's attendance
                else if (ac == 3)
                {
                    printAttendance(staff, staffCount);
                }
                // 4. Start a new day: everyone becomes absent until marked again
                else if (ac == 4)
                {
                    char confirm;
                    cout << "Start a new day? Everyone will be marked absent. (y/n): \n";
                    cin >> confirm;

                    if (confirm == 'y' || confirm == 'Y')
                    {
                        for (int i = 0; i < staffCount; i++)
                            staff[i].presentToday = false;
                        cout << "New day started. Mark attendance again." << endl;
                    }
                    else
                    {
                        cout << "No changes made." << endl;
                    }
                }
                // 5. Back to the Staff menu
                else if (ac == 5)
                {
                    cout << "Returning to Staff Menu" << endl;
                }
                else
                {
                    cout << "Invalid choice! Try again." << endl;
                }
            } while (ac != 5);
        }
        // 6. Payroll: pay table, payslips, deductions and closing the month
        else if (choice4 == 6){
            int pc;
            do
            {
                printHeader("Payroll");
                cout << "1. View payroll for all staff \n";
                cout << "2. Print payslip for one staff \n";
                cout << "3. Add damage / disciplinary deduction \n";
                cout << "4. Close the month (pay and reset) \n";
                cout << "5. Back \n";
                cout << "Enter your choice: \n";
                pc = readInt();
                // 1. Payroll table for all staff, with totals
                if (pc == 1)
                {
                    cout << left << setw(6) << "ID" << setw(12) << "NAME" << setw(6) << "DAYS"
                         << setw(11) << "GROSS" << setw(10) << "PENSION" << setw(10) << "TAX"
                         << setw(10) << "OTHER" << "NET" << endl;

                    float totalGross = 0, totalNet = 0, totalEmployerPension = 0;

                    for (int i = 0; i < staffCount; i++)
                    {
                        PayResult p = calculatePay(staff[i]);
                        totalGross += p.gross;
                        totalNet   += p.net;
                        totalEmployerPension += p.employerPension;

                        cout << left << setw(6) << staff[i].id << setw(12) << staff[i].name
                             << setw(6) << staff[i].daysWorked << setw(11) << p.gross
                             << setw(10) << p.pension << setw(10) << p.incomeTax
                             << setw(10) << p.otherDeductions << p.net << endl;
                    }

                    printDivider();
                    cout << "Total gross: " << totalGross << endl;
                    cout << "Total net (paid to staff): " << totalNet << endl;
                    cout << "Employer pension (cafe pays): " << totalEmployerPension << endl;
                    cout << "Total cost to cafe: " << totalGross + totalEmployerPension << endl;
                }
                // 2. Payslip for one staff member
                else if (pc == 2)
                {
                    int id;
                    cout << "Enter staff ID: ";
                    id = readInt();
                    int k = findStaff(staff, staffCount, id);

                    if (k == -1)
                    {
                        cout << "Staff ID not found." << endl;
                    }
                    else
                    {
                        PayResult p = calculatePay(staff[k]);

                        printHeader("PAYSLIP");
                        cout << "Name:        " << staff[k].name << endl;
                        cout << "Role:        " << staff[k].role << endl;
                        cout << "Base salary: " << staff[k].salary << endl;
                        cout << "Days worked: " << staff[k].daysWorked << " / " << WORKING_DAYS << endl;
                        printDivider();
                        cout << "Earned salary:     " << p.earned << endl;
                        if (staff[k].role == "Waiter")
                            cout << "Sales:             " << staff[k].totalSales << endl;
                        cout << "Commission:        " << p.commission << endl;
                        cout << "Gross pay:         " << p.gross << endl;
                        printDivider();
                        cout << "Pension (" << PENSION_RATE << "%):  " << p.pension << endl;
                        cout << "Taxable income:    " << p.taxable << endl;
                        cout << "Income tax:        " << p.incomeTax << endl;
                        cout << "Damage deduction:  " << staff[k].damageDeduction << endl;
                        cout << "Disciplinary:      " << staff[k].disciplinaryDeduction << endl;
                        printDivider();
                        cout << "NET PAY:           " << p.net << endl;
                        cout << "Employer pension (paid by cafe): " << p.employerPension << endl;
                    }
                }
                // 3. Add a damage or disciplinary deduction (in birr)
                else if (pc == 3)
                {
                    int id;
                    cout << "Enter staff ID: ";
                    id = readInt();
                    int k = findStaff(staff, staffCount, id);

                    if (k == -1)
                    {
                        cout << "Staff ID not found." << endl;
                    }
                    else
                    {
                        int type;
                        float amount;
                        cout << "1. Damage deduction \n";
                        cout << "2. Disciplinary deduction \n";
                        cout << "Enter your choice: \n";
                        type = readInt();

                        if (type != 1 && type != 2)
                        {
                            cout << "Invalid choice." << endl;
                        }
                        else
                        {
                            cout << "Enter amount (birr): ";
                            cin >> amount;

                            if (amount <= 0)
                            {
                                cout << "Amount must be above 0." << endl;
                            }
                            else
                            {
                                if (type == 1)
                                    staff[k].damageDeduction += amount;
                                else
                                    staff[k].disciplinaryDeduction += amount;

                                cout << "Deduction recorded for " << staff[k].name << "." << endl;
                            }
                        }
                    }
                }
                // 4. Close the month: after paying, reset days, sales and deductions
                else if (pc == 4)
                {
                    char reset;
                    cout << "Confirm all staff are paid and reset days, sales and deductions? (y/n): \n";
                    cin >> reset;

                    if (reset == 'y' || reset == 'Y')
                    {
                        for (int i = 0; i < staffCount; i++)
                        {
                            staff[i].daysWorked = 0;
                            staff[i].totalSales = 0;
                            staff[i].damageDeduction = 0;
                            staff[i].disciplinaryDeduction = 0;
                        }
                        cout << "Month closed. Counters reset." << endl;
                    }
                    else
                    {
                        cout << "Month not closed." << endl;
                    }
                }
                // 5. Back to the Staff menu
                else if (pc == 5)
                {
                    cout << "Returning to Staff Menu" << endl;
                }
                else
                {
                    cout << "Invalid choice! Try again." << endl;
                }
            } while (pc != 5);
        }
        // 7. Search: not built yet
        else if (choice4 == 7){
            cout << "Coming soon." << endl;
        }
        // 8. Exit: back to the main menu
        else if (choice4 == 8){
            cout << "Returning to Main Menu" << endl;
        }
        else {
            cout << "Invalid choice! Try again." << endl;
        }
    } while (choice4 != 8);
}