#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <cctype>
#include <cstdlib>

using namespace std;

void clearScreen() {
    system("cls");
}

void pauseForUser() {
    string input;
    cout << "\nPress R and Enter (or just Enter) to return to previous menu...";
    getline(cin, input);
}

bool isBackCmd(const string& s) {
    return s == "W" || s == "w";
}

bool isReturnCmd(const string& s) {
    return s == "R" || s == "r";
}

string toLowerStr(string s) {
    for (size_t i = 0; i < s.size(); ++i) {
        s[i] = static_cast<char>(tolower(static_cast<unsigned char>(s[i])));
    }
    return s;
}

// Helper for wizard steps supporting W (step back) and R (return to menu)
enum StepStatus {
    STEP_OK,
    STEP_BACK,
    STEP_CANCEL
};

template <typename T>
StepStatus promptNumberStep(const string& prompt, T minVal, bool allowBack, T& outVal, bool hasDefault = false) {
    string input;
    while (true) {
        cout << prompt;
        if (hasDefault) {
            cout << " [Current: " << outVal << ", Enter = Keep";
            if (allowBack) cout << ", W = Back";
            cout << ", R = Cancel]: ";
        } else if (allowBack) {
            cout << " [W = Back, R = Cancel]: ";
        } else {
            cout << " [R = Cancel]: ";
        }

        getline(cin, input);
        if (isReturnCmd(input)) {
            return STEP_CANCEL;
        }
        if (allowBack && isBackCmd(input)) {
            return STEP_BACK;
        }
        if (hasDefault && input.empty()) {
            return STEP_OK;
        }

        stringstream ss(input);
        T parsed;
        if (ss >> parsed && ss.eof() && parsed >= minVal) {
            outVal = parsed;
            return STEP_OK;
        }
        cout << "Invalid input! Enter a number >= " << minVal;
        if (hasDefault) cout << ", Enter to keep";
        if (allowBack) cout << ", W to go back";
        cout << ", or R to cancel.\n";
    }
}

StepStatus promptStringStep(const string& prompt, bool allowBack, string& outVal, bool hasDefault = false) {
    string input;
    while (true) {
        cout << prompt;
        if (hasDefault) {
            cout << " [Current: " << outVal << ", Enter = Keep";
            if (allowBack) cout << ", W = Back";
            cout << ", R = Cancel]: ";
        } else if (allowBack) {
            cout << " [W = Back, R = Cancel]: ";
        } else {
            cout << " [R = Cancel]: ";
        }

        getline(cin, input);
        if (isReturnCmd(input)) {
            return STEP_CANCEL;
        }
        if (allowBack && isBackCmd(input)) {
            return STEP_BACK;
        }
        if (hasDefault && input.empty()) {
            return STEP_OK;
        }
        if (!input.empty()) {
            outVal = input;
            return STEP_OK;
        }
        cout << "Input cannot be empty";
        if (hasDefault) cout << " (press Enter to keep current)";
        if (allowBack) cout << " (or W to go back)";
        cout << " (or R to cancel).\n";
    }
}

// Base Class: Employee
class Employee {
protected:
    int id;
    string name;
    string department;
    double baseSalary;

public:
    Employee(int id, string name, string department, double baseSalary)
        : id(id), name(name), department(department), baseSalary(baseSalary) {}

    virtual ~Employee() {}

    int getId() const { return id; }
    string getName() const { return name; }
    string getDepartment() const { return department; }
    double getBaseSalary() const { return baseSalary; }

    void setId(int newId) { id = newId; }
    void setName(const string& n) { name = n; }
    void setDepartment(const string& d) { department = d; }
    void setBaseSalary(double s) { baseSalary = s; }

    virtual string getType() const = 0;
    virtual double calculateGrossPay(double extraMetric) const = 0;

    virtual void displaySummary() const {
        cout << left << setw(6) << id
             << setw(18) << name.substr(0, 17)
             << setw(15) << department.substr(0, 14)
             << setw(12) << getType()
             << "Rs. " << fixed << setprecision(2) << baseSalary << "\n";
    }

    virtual string toFileString() const = 0;
};

// Derived Class 1: Full-Time Employee (extraMetric = allowance)
class FullTimeEmployee : public Employee {
public:
    FullTimeEmployee(int id, string name, string department, double baseSalary)
        : Employee(id, name, department, baseSalary) {}

    string getType() const override { return "Full-Time"; }

    double calculateGrossPay(double allowance) const override {
        return baseSalary + allowance;
    }

    string toFileString() const override {
        ostringstream oss;
        oss << "FT|" << id << "|" << name << "|" << department << "|" << baseSalary;
        return oss.str();
    }
};

// Derived Class 2: Part-Time Employee (extraMetric = hours worked; baseSalary = hourly rate)
class PartTimeEmployee : public Employee {
public:
    PartTimeEmployee(int id, string name, string department, double hourlyRate)
        : Employee(id, name, department, hourlyRate) {}

    string getType() const override { return "Part-Time"; }

    double calculateGrossPay(double hoursWorked) const override {
        return baseSalary * hoursWorked;
    }

    string toFileString() const override {
        ostringstream oss;
        oss << "PT|" << id << "|" << name << "|" << department << "|" << baseSalary;
        return oss.str();
    }
};

// Manager Class: CRUD, Search/Filter, Payroll, and File Handling
class PayrollManager {
private:
    vector<Employee*> employees;
    const string dataFile;
    const string payslipFile;

    int findIndexById(int id, int ignoreIndex = -1) const {
        for (size_t i = 0; i < employees.size(); ++i) {
            if (static_cast<int>(i) == ignoreIndex) continue;
            if (employees[i]->getId() == id) return static_cast<int>(i);
        }
        return -1;
    }

    void printTableHeader() const {
        cout << left << setw(6) << "ID"
             << setw(18) << "Name"
             << setw(15) << "Department"
             << setw(12) << "Type"
             << "Base/Rate\n";
        cout << string(65, '-') << "\n";
    }

    Employee* createEmployeeByType(int typeChoice, int id, const string& name, const string& dept, double rateOrSalary) const {
        if (typeChoice == 1) {
            return new FullTimeEmployee(id, name, dept, rateOrSalary);
        }
        return new PartTimeEmployee(id, name, dept, rateOrSalary);
    }

public:
    PayrollManager() : dataFile("employees.txt"), payslipFile("payslips.txt") {}

    ~PayrollManager() {
        clearEmployees();
    }

    void clearEmployees() {
        for (size_t i = 0; i < employees.size(); ++i) {
            delete employees[i];
        }
        employees.clear();
    }

    void loadFromFile() {
        clearEmployees();
        ifstream in(dataFile.c_str());
        if (!in.is_open()) {
            return;
        }

        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string type, idStr, name, dept, salStr;

            if (getline(ss, type, '|') &&
                getline(ss, idStr, '|') &&
                getline(ss, name, '|') &&
                getline(ss, dept, '|') &&
                getline(ss, salStr, '|')) {
                int id = atoi(idStr.c_str());
                double sal = atof(salStr.c_str());
                if (type == "FT") {
                    employees.push_back(new FullTimeEmployee(id, name, dept, sal));
                } else if (type == "PT") {
                    employees.push_back(new PartTimeEmployee(id, name, dept, sal));
                }
            }
        }
        in.close();
    }

    void saveToFile() const {
        ofstream out(dataFile.c_str());
        if (!out.is_open()) {
            cout << "Error saving records to " << dataFile << "!\n";
            return;
        }
        for (size_t i = 0; i < employees.size(); ++i) {
            out << employees[i]->toFileString() << "\n";
        }
        out.close();
    }

    void addEmployee() {
        int id = 0;
        string name = "";
        string dept = "";
        int typeChoice = 1;
        double rateOrSalary = 0.0;

        bool hasId = false;
        bool hasName = false;
        bool hasDept = false;
        bool hasType = false;
        bool hasRate = false;

        int step = 1;
        while (step <= 5) {
            clearScreen();
            cout << "--- Add Employee (Enter R = Cancel) ---\n\n";
            cout << "Current Draft:\n";
            cout << "  1. Employee ID   : " << (hasId ? to_string(id) : "(not set)") << "\n";
            cout << "  2. Full Name     : " << (hasName ? name : "(not set)") << "\n";
            cout << "  3. Department    : " << (hasDept ? dept : "(not set)") << "\n";
            cout << "  4. Type          : " << (hasType ? (typeChoice == 1 ? "Full-Time" : "Part-Time") : "(not set)") << "\n";
            if (hasType) {
                cout << "  5. " << (typeChoice == 1 ? "Base Salary  " : "Hourly Rate  ")
                     << ": " << (hasRate ? to_string(rateOrSalary) : "(not set)") << "\n";
            }
            cout << "\n";

            StepStatus st = STEP_OK;
            if (step == 1) {
                st = promptNumberStep<int>("Enter Employee ID", 1, false, id, hasId);
                if (st == STEP_CANCEL) return;
                if (findIndexById(id) != -1) {
                    cout << "An employee with ID " << id << " already exists!\n";
                    pauseForUser();
                    continue;
                }
                hasId = true;
                step = 2;
            } else if (step == 2) {
                st = promptStringStep("Enter Full Name", true, name, hasName);
                if (st == STEP_CANCEL) return;
                if (st == STEP_BACK) { step = 1; continue; }
                hasName = true;
                step = 3;
            } else if (step == 3) {
                st = promptStringStep("Enter Department", true, dept, hasDept);
                if (st == STEP_CANCEL) return;
                if (st == STEP_BACK) { step = 2; continue; }
                hasDept = true;
                step = 4;
            } else if (step == 4) {
                while (true) {
                    st = promptNumberStep<int>("Type (1 = Full-Time, 2 = Part-Time)", 1, true, typeChoice, hasType);
                    if (st == STEP_CANCEL) return;
                    if (st == STEP_BACK) { step = 3; break; }
                    if (typeChoice == 1 || typeChoice == 2) {
                        hasType = true;
                        step = 5;
                        break;
                    }
                    cout << "Please enter 1 for Full-Time or 2 for Part-Time.\n";
                }
            } else if (step == 5) {
                string label = (typeChoice == 1) ? "Enter Monthly Base Salary" : "Enter Hourly Rate";
                st = promptNumberStep<double>(label, 0.0, true, rateOrSalary, hasRate);
                if (st == STEP_CANCEL) return;
                if (st == STEP_BACK) { step = 4; continue; }
                hasRate = true;
                step = 6;
            }
        }

        if (findIndexById(id) != -1) {
            cout << "\nError: Employee ID " << id << " is already in use.\n";
            pauseForUser();
            return;
        }

        employees.push_back(createEmployeeByType(typeChoice, id, name, dept, rateOrSalary));
        saveToFile();
        cout << "\nEmployee added and saved successfully!\n";
        pauseForUser();
    }

    void viewAllEmployeesTable() const {
        cout << "--- All Employees ---\n\n";
        if (employees.empty()) {
            cout << "No employees found.\n";
            cout << "Loaded / Total Employee Records: 0\n";
            return;
        }
        printTableHeader();
        for (size_t i = 0; i < employees.size(); ++i) {
            employees[i]->displaySummary();
        }
        cout << string(65, '-') << "\n";
        cout << "Loaded / Total Employee Records: " << employees.size() << "\n";
    }

    void searchById() const {
        cout << "--- Search Employee by ID ---\n\n";
        int id = 0;
        if (promptNumberStep<int>("Enter Employee ID to search", 1, false, id, false) != STEP_OK) return;

        int idx = findIndexById(id);
        if (idx == -1) {
            cout << "\nEmployee with ID " << id << " not found.\n";
            return;
        }
        cout << "\n--- Employee Found ---\n";
        printTableHeader();
        employees[idx]->displaySummary();
    }

    void searchByName() const {
        cout << "--- Search Employee by Name ---\n\n";
        string query;
        if (promptStringStep("Enter Name or keyword to search", false, query, false) != STEP_OK) return;

        string lowerQuery = toLowerStr(query);
        int matches = 0;
        cout << "\n";
        for (size_t i = 0; i < employees.size(); ++i) {
            if (toLowerStr(employees[i]->getName()).find(lowerQuery) != string::npos) {
                if (matches == 0) printTableHeader();
                employees[i]->displaySummary();
                ++matches;
            }
        }
        if (matches == 0) {
            cout << "No employees matched name \"" << query << "\".\n";
        } else {
            cout << string(65, '-') << "\n";
            cout << "Matching Records: " << matches << "\n";
        }
    }

    void filterByDepartment() const {
        cout << "--- Filter Employees by Department ---\n\n";
        string dept;
        if (promptStringStep("Enter Department name", false, dept, false) != STEP_OK) return;

        string lowerDept = toLowerStr(dept);
        int matches = 0;
        cout << "\n";
        for (size_t i = 0; i < employees.size(); ++i) {
            if (toLowerStr(employees[i]->getDepartment()).find(lowerDept) != string::npos) {
                if (matches == 0) printTableHeader();
                employees[i]->displaySummary();
                ++matches;
            }
        }
        if (matches == 0) {
            cout << "No employees found in department \"" << dept << "\".\n";
        } else {
            cout << string(65, '-') << "\n";
            cout << "Matching Records: " << matches << "\n";
        }
    }

    void filterByType() const {
        cout << "--- Filter Employees by Type ---\n\n";
        int typeChoice = 1;
        while (true) {
            StepStatus st = promptNumberStep<int>("Select Type (1 = Full-Time, 2 = Part-Time)", 1, false, typeChoice, false);
            if (st == STEP_CANCEL) return;
            if (typeChoice == 1 || typeChoice == 2) break;
            cout << "Please enter 1 or 2.\n";
        }

        string targetType = (typeChoice == 1) ? "Full-Time" : "Part-Time";
        int matches = 0;
        cout << "\n";
        for (size_t i = 0; i < employees.size(); ++i) {
            if (employees[i]->getType() == targetType) {
                if (matches == 0) printTableHeader();
                employees[i]->displaySummary();
                ++matches;
            }
        }
        if (matches == 0) {
            cout << "No " << targetType << " employees found.\n";
        } else {
            cout << string(65, '-') << "\n";
            cout << "Total " << targetType << " Employees: " << matches << "\n";
        }
    }

    void viewAndSearchMenu() const {
        string pad = "                         ";
        while (true) {
            clearScreen();
            cout << "\n\n\n";
            cout << pad << "======================================\n";
            cout << pad << "       VIEW & SEARCH EMPLOYEES        \n";
            cout << pad << "======================================\n\n";
            cout << pad << "   1. View All Employees\n";
            cout << pad << "   2. Search by ID\n";
            cout << pad << "   3. Search by Name\n";
            cout << pad << "   R. Return to Main Menu\n\n";
            cout << pad << "======================================\n";
            cout << pad << "Choose an option (1-3 or R): ";

            string input;
            getline(cin, input);
            if (isReturnCmd(input)) {
                return;
            }

            int choice = 0;
            stringstream ss(input);
            if (!(ss >> choice) || !ss.eof()) {
                clearScreen();
                cout << "Invalid choice. Enter 1-3 or R to return.\n";
                pauseForUser();
                continue;
            }

            clearScreen();
            switch (choice) {
                case 1:
                    viewAllEmployeesTable();
                    pauseForUser();
                    break;
                case 2:
                    searchById();
                    pauseForUser();
                    break;
                case 3:
                    searchByName();
                    pauseForUser();
                    break;
                default:
                    cout << "Please select an option between 1 and 3, or press R to return.\n";
                    pauseForUser();
                    break;
            }
        }
    }

    void updateEmployee() {
        cout << "--- Update Employee ---\n\n";
        int id = 0;
        if (promptNumberStep<int>("Enter Employee ID to update", 1, false, id, false) != STEP_OK) return;

        int idx = findIndexById(id);
        if (idx == -1) {
            cout << "\nEmployee not found.\n";
            pauseForUser();
            return;
        }

        while (true) {
            Employee* emp = employees[idx];
            clearScreen();
            cout << "--- Update Employee: " << emp->getName() << " (ID: " << emp->getId() << ") ---\n\n";
            printTableHeader();
            emp->displaySummary();
            cout << "\nSelect what you want to update:\n";
            cout << "  1. Update Employee ID\n";
            cout << "  2. Update Full Name\n";
            cout << "  3. Update Department\n";
            cout << "  4. Update Type (Full-Time / Part-Time)\n";
            cout << "  5. Update " << (emp->getType() == "Full-Time" ? "Monthly Base Salary" : "Hourly Rate") << "\n";
            cout << "  R. Return to Main Menu\n\n";
            cout << "Choose an option (1-5 or R): ";

            string input;
            getline(cin, input);
            if (isReturnCmd(input)) {
                return;
            }

            int opt = 0;
            stringstream ss(input);
            if (!(ss >> opt) || !ss.eof()) {
                cout << "Invalid input.\n";
                pauseForUser();
                continue;
            }

            if (opt == 1) {
                int newId = emp->getId();
                if (promptNumberStep<int>("Enter New Employee ID", 1, false, newId, true) != STEP_OK) continue;
                if (findIndexById(newId, idx) != -1) {
                    cout << "\nEmployee ID " << newId << " already belongs to another employee!\n";
                    pauseForUser();
                    continue;
                }
                emp->setId(newId);
                saveToFile();
                cout << "\nEmployee ID updated and saved!\n";
                pauseForUser();
            } else if (opt == 2) {
                string newName = emp->getName();
                if (promptStringStep("Enter New Full Name", false, newName, true) != STEP_OK) continue;
                emp->setName(newName);
                saveToFile();
                cout << "\nFull Name updated and saved!\n";
                pauseForUser();
            } else if (opt == 3) {
                string newDept = emp->getDepartment();
                if (promptStringStep("Enter New Department", false, newDept, true) != STEP_OK) continue;
                emp->setDepartment(newDept);
                saveToFile();
                cout << "\nDepartment updated and saved!\n";
                pauseForUser();
            } else if (opt == 4) {
                int newType = (emp->getType() == "Full-Time") ? 1 : 2;
                while (true) {
                    StepStatus st = promptNumberStep<int>("New Type (1 = Full-Time, 2 = Part-Time)", 1, false, newType, true);
                    if (st != STEP_OK) { newType = 0; break; }
                    if (newType == 1 || newType == 2) break;
                    cout << "Please enter 1 or 2.\n";
                }
                if (newType == 0) continue;

                double newRate = emp->getBaseSalary();
                string ratePrompt = (newType == 1) ? "Enter Monthly Base Salary for Full-Time" : "Enter Hourly Rate for Part-Time";
                if (promptNumberStep<double>(ratePrompt, 0.0, false, newRate, true) != STEP_OK) continue;

                Employee* replacement = createEmployeeByType(newType, emp->getId(), emp->getName(), emp->getDepartment(), newRate);
                delete emp;
                employees[idx] = replacement;
                saveToFile();
                cout << "\nEmployment type and pay rate updated and saved!\n";
                pauseForUser();
            } else if (opt == 5) {
                double newVal = emp->getBaseSalary();
                string prompt = (emp->getType() == "Full-Time") ? "Enter New Monthly Base Salary" : "Enter New Hourly Rate";
                if (promptNumberStep<double>(prompt, 0.0, false, newVal, true) != STEP_OK) continue;
                emp->setBaseSalary(newVal);
                saveToFile();
                cout << "\nPay rate updated and saved!\n";
                pauseForUser();
            } else {
                cout << "Please select an option between 1 and 5, or press R to return.\n";
                pauseForUser();
            }
        }
    }

    void deleteEmployee() {
        cout << "--- Delete Employee ---\n\n";
        int id = 0;
        if (promptNumberStep<int>("Enter Employee ID to delete", 1, false, id, false) != STEP_OK) return;

        int idx = findIndexById(id);
        if (idx == -1) {
            cout << "\nEmployee not found.\n";
            pauseForUser();
            return;
        }

        delete employees[idx];
        employees.erase(employees.begin() + idx);
        saveToFile();
        cout << "\nEmployee deleted and saved successfully!\n";
        pauseForUser();
    }

    void generatePayslip() const {
        cout << "--- Generate & Save Payslip ---\n\n";
        int id = 0;
        if (promptNumberStep<int>("Enter Employee ID for payslip", 1, false, id, false) != STEP_OK) return;

        int idx = findIndexById(id);
        if (idx == -1) {
            cout << "\nEmployee not found.\n";
            pauseForUser();
            return;
        }

        const Employee* emp = employees[idx];
        double metric = 0.0;
        if (emp->getType() == "Full-Time") {
            if (promptNumberStep<double>("Enter Monthly Allowance", 0.0, false, metric, false) != STEP_OK) return;
        } else {
            if (promptNumberStep<double>("Enter Hours Worked", 0.0, false, metric, false) != STEP_OK) return;
        }

        double deduction = 0.0;
        if (promptNumberStep<double>("Enter Total Deductions (Tax/Leave/PF)", 0.0, false, deduction, false) != STEP_OK) return;

        double grossPay = emp->calculateGrossPay(metric);
        double netPay = grossPay - deduction;
        if (netPay < 0) netPay = 0;

        ostringstream slip;
        slip << "\n========================================\n"
             << "            MONTHLY PAYSLIP             \n"
             << "========================================\n"
             << "Employee ID  : " << emp->getId() << "\n"
             << "Name         : " << emp->getName() << "\n"
             << "Department   : " << emp->getDepartment() << "\n"
             << "Type         : " << emp->getType() << "\n"
             << fixed << setprecision(2)
             << "Gross Pay    : Rs. " << grossPay << "\n"
             << "Deductions   : Rs. " << deduction << "\n"
             << "Net Pay      : Rs. " << netPay << "\n"
             << "========================================\n";

        cout << slip.str();

        ofstream out(payslipFile.c_str(), ios::app);
        if (out.is_open()) {
            out << slip.str();
            out.close();
            cout << "Payslip saved to " << payslipFile << ".\n";
        } else {
            cout << "Warning: Could not write to " << payslipFile << ".\n";
        }
        pauseForUser();
    }
};

int main() {
    PayrollManager manager;
    manager.loadFromFile();

    string pad = "                         ";

    while (true) {
        clearScreen();
        cout << "\n\n\n";
        cout << pad << "======================================\n";
        cout << pad << "       EMPLOYEE PAYROLL SYSTEM        \n";
        cout << pad << "======================================\n\n";
        cout << pad << "   1. Add Employee\n";
        cout << pad << "   2. View & Search Employees\n";
        cout << pad << "   3. Update Employee\n";
        cout << pad << "   4. Delete Employee\n";
        cout << pad << "   5. Generate & Save Payslip\n";
        cout << pad << "   6. Exit\n\n";
        cout << pad << "======================================\n";
        cout << pad << "Choose an option (1-6): ";

        string input;
        getline(cin, input);

        int choice = 0;
        stringstream ss(input);
        if (!(ss >> choice) || !ss.eof()) {
            clearScreen();
            cout << "Invalid input! Please enter a number between 1 and 6.\n";
            pauseForUser();
            continue;
        }

        if (choice == 6) {
            clearScreen();
            manager.saveToFile();
            cout << "Exiting program. Goodbye!\n";
            return 0;
        }

        clearScreen();
        switch (choice) {
            case 1:
                manager.addEmployee();
                break;
            case 2:
                manager.viewAndSearchMenu();
                break;
            case 3:
                manager.updateEmployee();
                break;
            case 4:
                manager.deleteEmployee();
                break;
            case 5:
                manager.generatePayslip();
                break;
            default:
                cout << "Please select a valid option between 1 and 6.\n";
                pauseForUser();
                break;
        }
    }
}
