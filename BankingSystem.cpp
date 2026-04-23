#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <ctime>
#include <stdexcept>
#include <cmath>

using namespace std;

string currentDate() {
    time_t now = time(0);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", localtime(&now));
    return string(buf);
}

class Transaction {
private:
    string type;    
    double amount;
    double balanceAfter;
    string date;

public:
    Transaction(const string& t, double amt, double bal)
        : type(t), amount(amt), balanceAfter(bal), date(currentDate()) {}

    void display() const {
        cout << left << setw(12) << date
             << setw(12) << type
             << setw(12) << fixed << setprecision(2) << amount
             << "Balance: " << balanceAfter << endl;
    }

    string getType()   const { return type; }
    double getAmount() const { return amount; }
};

class Account {
protected:
    string accountNo;
    double balance;
    vector<Transaction> history;

public:
    Account(const string& accNo, double initialBalance)
        : accountNo(accNo), balance(initialBalance) {}

    virtual ~Account() {}

    virtual bool withdraw(double amount) = 0;
    virtual void deposit(double amount) = 0;
    virtual string getType() const = 0;

    double getBalance()      const { return balance; }
    string getAccountNo()    const { return accountNo; }

    void printStatement() const {
        cout << "\n--- Statement for Account: " << accountNo
             << " [" << getType() << "] ---\n";
        cout << left << setw(12) << "Date"
             << setw(12) << "Type"
             << setw(12) << "Amount"
             << "Balance After\n";
        cout << string(52, '-') << "\n";
        for (const auto& t : history)
            t.display();
        cout << "Current Balance: " << fixed << setprecision(2)
             << balance << "\n";
    }
};

class SavingsAccount : public Account {
private:
    double minBalance;
    double interestRate;  

public:
    SavingsAccount(const string& accNo, double initialBalance,
                   double minBal = 500.0, double rate = 4.0)
        : Account(accNo, initialBalance),
          minBalance(minBal), interestRate(rate) {}

    string getType() const override { return "SAVINGS"; }

    void deposit(double amount) override {
        if (amount <= 0)
            throw invalid_argument("Deposit amount must be positive.");
        balance += amount;
        history.emplace_back("DEPOSIT", amount, balance);
        cout << "Deposited " << amount << ". New balance: " << balance << "\n";
    }

    bool withdraw(double amount) override {
        if (amount <= 0)
            throw invalid_argument("Withdrawal amount must be positive.");
        if (balance - amount < minBalance) {
            cout << "Cannot withdraw " << amount
                 << ". Minimum balance of " << minBalance
                 << " must be maintained.\n";
            return false;
        }
        balance -= amount;
        history.emplace_back("WITHDRAW", amount, balance);
        cout << "Withdrawn " << amount << ". New balance: " << balance << "\n";
        return true;
    }

    void applyInterest() {
        double interest = balance * (interestRate / 100.0);
        balance += interest;
        history.emplace_back("INTEREST", interest, balance);
        cout << "Interest applied: " << interest
             << ". New balance: " << balance << "\n";
    }
};

class CurrentAccount : public Account {
private:
    double overdraftLimit;

public:
    CurrentAccount(const string& accNo, double initialBalance,
                   double overdraft = 1000.0)
        : Account(accNo, initialBalance), overdraftLimit(overdraft) {}

    string getType() const override { return "CURRENT"; }

    void deposit(double amount) override {
        if (amount <= 0)
            throw invalid_argument("Deposit amount must be positive.");
        balance += amount;
        history.emplace_back("DEPOSIT", amount, balance);
        cout << "Deposited " << amount << ". New balance: " << balance << "\n";
    }

    bool withdraw(double amount) override {
        if (amount <= 0)
            throw invalid_argument("Withdrawal amount must be positive.");
        if (balance - amount < -overdraftLimit) {
            cout << "Cannot withdraw " << amount
                 << ". Overdraft limit of " << overdraftLimit
                 << " would be exceeded.\n";
            return false;
        }
        balance -= amount;
        history.emplace_back("WITHDRAW", amount, balance);
        cout << "Withdrawn " << amount << ". New balance: " << balance << "\n";
        return true;
    }
};

class Loan {
private:
    string loanId;
    double principal;
    double interestRate;
    int tenureMonths;
    bool approved;

public:
    Loan(const string& id, double amt, double rate, int tenure)
        : loanId(id), principal(amt), interestRate(rate),
          tenureMonths(tenure), approved(false) {}

    void approve() {
        approved = true;
        cout << "Loan " << loanId << " approved.\n";
    }

    double monthlyEMI() const {
        double r = interestRate / (12 * 100);
        return (principal * r * pow(1 + r, tenureMonths))
               / (pow(1 + r, tenureMonths) - 1);
    }

    void display() const {
        cout << "Loan ID: " << loanId
             << "  Amount: " << principal
             << "  Rate: " << interestRate << "%"
             << "  Tenure: " << tenureMonths << " months"
             << "  Status: " << (approved ? "Approved" : "Pending")
             << "  EMI: " << fixed << setprecision(2) << monthlyEMI()
             << "\n";
    }

    bool isApproved() const { return approved; }
    string getId()    const { return loanId; }
};

class Person {
protected:
    string name;
    string id;
    string phone;

public:
    Person(const string& n, const string& i, const string& p)
        : name(n), id(i), phone(p) {}

    virtual ~Person() {}

    virtual void displayInfo() const {
        cout << "Name: " << name << "  ID: " << id
             << "  Phone: " << phone << "\n";
    }

    string getName() const { return name; }
    string getId()   const { return id; }
};

class Customer : public Person {
private:
    vector<Account*> accounts;  
    vector<Loan>     loans;

public:
    Customer(const string& n, const string& i, const string& p)
        : Person(n, i, p) {}

    ~Customer() {
        for (auto acc : accounts)
            delete acc;
    }

    void addAccount(Account* acc) {
        accounts.push_back(acc);
        cout << "Account " << acc->getAccountNo()
             << " linked to " << name << "\n";
    }

    void applyForLoan(const string& loanId, double amount,
                      double rate, int tenure) {
        loans.emplace_back(loanId, amount, rate, tenure);
        cout << name << " applied for loan " << loanId << "\n";
    }

    bool transfer(const string& fromAccNo, Account* toAccount, double amount) {
        for (auto acc : accounts) {
            if (acc->getAccountNo() == fromAccNo) {
                if (acc->withdraw(amount)) {
                    toAccount->deposit(amount);
                    cout << "Transfer of " << amount << " from "
                         << fromAccNo << " to "
                         << toAccount->getAccountNo() << " done.\n";
                    return true;
                }
                return false;
            }
        }
        cout << "Source account not found.\n";
        return false;
    }

    void viewAllStatements() const {
        for (const auto acc : accounts)
            acc->printStatement();
    }

    void viewLoans() const {
        if (loans.empty()) { cout << "No loans.\n"; return; }
        for (const auto& l : loans) l.display();
    }

    Account* getAccount(const string& accNo) {
        for (auto acc : accounts)
            if (acc->getAccountNo() == accNo) return acc;
        return nullptr;
    }

    vector<Loan>& getLoans() { return loans; }

    void displayInfo() const override {
        cout << "=== Customer ===\n";
        Person::displayInfo();
        cout << "Accounts: " << accounts.size()
             << "  Loans: " << loans.size() << "\n";
    }
};

class BankStaff : public Person {
private:
    string employeeId;
    string branch;

public:
    BankStaff(const string& n, const string& i,
              const string& p, const string& empId, const string& br)
        : Person(n, i, p), employeeId(empId), branch(br) {}

    void approveLoan(Customer& customer, const string& loanId) {
        for (auto& loan : customer.getLoans()) {
            if (loan.getId() == loanId) {
                loan.approve();
                return;
            }
        }
        cout << "Loan " << loanId << " not found.\n";
    }

    void generateReport(const Customer& customer) const {
        cout << "\n====== Bank Report by " << name << " ======\n";
        customer.displayInfo();
    }

    void displayInfo() const override {
        cout << "=== Bank Staff ===\n";
        Person::displayInfo();
        cout << "Employee ID: " << employeeId
             << "  Branch: " << branch << "\n";
    }
};

void processTransaction(Account* acc, const string& type, double amount) {
    cout << "\n[Polymorphic call on " << acc->getType() << " account]\n";
    if (type == "DEPOSIT")
        acc->deposit(amount);
    else if (type == "WITHDRAW")
        acc->withdraw(amount);
}

void displayMainMenu() {
    cout << "\n========================================\n";
    cout << "       BANKING SYSTEM MENU\n";
    cout << "========================================\n";
    cout << "1. Create Customer\n";
    cout << "2. Add Account to Customer\n";
    cout << "3. Deposit Money\n";
    cout << "4. Withdraw Money\n";
    cout << "5. Transfer Funds\n";
    cout << "6. Apply for Loan\n";
    cout << "7. View Customer Info\n";
    cout << "8. View Account Statement\n";
    cout << "9. View Customer Loans\n";
    cout << "10. Approve Loan (Staff)\n";
    cout << "11. Apply Interest to Savings\n";
    cout << "12. Exit\n";
    cout << "========================================\n";
    cout << "Enter your choice (1-12): ";
}

int main() {
    cout << fixed << setprecision(2);
    cout << "========================================\n";
    cout << "   BANKING SYSTEM — OOP DEMO (C++)\n";
    cout << "========================================\n\n";

    vector<Customer*> customers;
    BankStaff staff("Ravi Kumar", "S001", "9876543210", "EMP100", "Chennai");

    int choice;
    while (true) {
        displayMainMenu();
        cin >> choice;
        cin.ignore();

        try {
            if (choice == 1) {
                // Create Customer
                string name, id, phone;
                cout << "\nEnter Customer Name: ";
                getline(cin, name);
                cout << "Enter Customer ID: ";
                getline(cin, id);
                cout << "Enter Phone Number: ";
                getline(cin, phone);

                customers.push_back(new Customer(name, id, phone));
                cout << "Customer created successfully!\n";

            } else if (choice == 2) {
                // Add Account to Customer
                if (customers.empty()) {
                    cout << "No customers available. Please create a customer first.\n";
                    continue;
                }

                cout << "\nAvailable Customers:\n";
                for (size_t i = 0; i < customers.size(); i++) {
                    cout << i + 1 << ". " << customers[i]->getName() << " (ID: " << customers[i]->getId() << ")\n";
                }
                cout << "Select Customer (1-" << customers.size() << "): ";
                int custChoice;
                cin >> custChoice;
                cin.ignore();

                if (custChoice < 1 || custChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                Customer* selectedCustomer = customers[custChoice - 1];

                string accNo;
                double initialBal;
                cout << "Enter Account Number: ";
                getline(cin, accNo);
                cout << "Enter Initial Balance: ";
                cin >> initialBal;
                cin.ignore();

                cout << "Account Type:\n1. Savings\n2. Current\nSelect (1-2): ";
                int accType;
                cin >> accType;
                cin.ignore();

                if (accType == 1) {
                    double minBal;
                    cout << "Enter Minimum Balance (default 500): ";
                    string input;
                    getline(cin, input);
                    minBal = input.empty() ? 500.0 : stod(input);

                    selectedCustomer->addAccount(new SavingsAccount(accNo, initialBal, minBal));
                } else if (accType == 2) {
                    double overdraft;
                    cout << "Enter Overdraft Limit (default 1000): ";
                    string input;
                    getline(cin, input);
                    overdraft = input.empty() ? 1000.0 : stod(input);

                    selectedCustomer->addAccount(new CurrentAccount(accNo, initialBal, overdraft));
                } else {
                    cout << "Invalid account type!\n";
                }

            } else if (choice == 3) {
                // Deposit Money
                if (customers.empty()) {
                    cout << "No customers available.\n";
                    continue;
                }

                cout << "\nAvailable Customers:\n";
                for (size_t i = 0; i < customers.size(); i++)
                    cout << i + 1 << ". " << customers[i]->getName() << "\n";
                cout << "Select Customer (1-" << customers.size() << "): ";
                int custChoice;
                cin >> custChoice;
                cin.ignore();

                if (custChoice < 1 || custChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                Customer* selectedCustomer = customers[custChoice - 1];
                string accNo;
                cout << "Enter Account Number: ";
                getline(cin, accNo);
                double amount;
                cout << "Enter Deposit Amount: ";
                cin >> amount;
                cin.ignore();

                Account* acc = selectedCustomer->getAccount(accNo);
                if (acc)
                    acc->deposit(amount);
                else
                    cout << "Account not found!\n";

            } else if (choice == 4) {
                // Withdraw Money
                if (customers.empty()) {
                    cout << "No customers available.\n";
                    continue;
                }

                cout << "\nAvailable Customers:\n";
                for (size_t i = 0; i < customers.size(); i++)
                    cout << i + 1 << ". " << customers[i]->getName() << "\n";
                cout << "Select Customer (1-" << customers.size() << "): ";
                int custChoice;
                cin >> custChoice;
                cin.ignore();

                if (custChoice < 1 || custChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                Customer* selectedCustomer = customers[custChoice - 1];
                string accNo;
                cout << "Enter Account Number: ";
                getline(cin, accNo);
                double amount;
                cout << "Enter Withdrawal Amount: ";
                cin >> amount;
                cin.ignore();

                Account* acc = selectedCustomer->getAccount(accNo);
                if (acc)
                    acc->withdraw(amount);
                else
                    cout << "Account not found!\n";

            } else if (choice == 5) {
                // Transfer Funds
                if (customers.size() < 2) {
                    cout << "Need at least 2 customers for transfer.\n";
                    continue;
                }

                cout << "\nFrom Customer:\n";
                for (size_t i = 0; i < customers.size(); i++)
                    cout << i + 1 << ". " << customers[i]->getName() << "\n";
                cout << "Select (1-" << customers.size() << "): ";
                int fromChoice;
                cin >> fromChoice;
                cin.ignore();

                if (fromChoice < 1 || fromChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                Customer* fromCustomer = customers[fromChoice - 1];
                string fromAccNo;
                cout << "Enter From Account Number: ";
                getline(cin, fromAccNo);

                cout << "\nTo Customer:\n";
                for (size_t i = 0; i < customers.size(); i++)
                    cout << i + 1 << ". " << customers[i]->getName() << "\n";
                cout << "Select (1-" << customers.size() << "): ";
                int toChoice;
                cin >> toChoice;
                cin.ignore();

                if (toChoice < 1 || toChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                Customer* toCustomer = customers[toChoice - 1];
                string toAccNo;
                cout << "Enter To Account Number: ";
                getline(cin, toAccNo);

                double amount;
                cout << "Enter Transfer Amount: ";
                cin >> amount;
                cin.ignore();

                Account* toAcc = toCustomer->getAccount(toAccNo);
                if (toAcc)
                    fromCustomer->transfer(fromAccNo, toAcc, amount);
                else
                    cout << "Recipient account not found!\n";

            } else if (choice == 6) {
                // Apply for Loan
                if (customers.empty()) {
                    cout << "No customers available.\n";
                    continue;
                }

                cout << "\nAvailable Customers:\n";
                for (size_t i = 0; i < customers.size(); i++)
                    cout << i + 1 << ". " << customers[i]->getName() << "\n";
                cout << "Select Customer (1-" << customers.size() << "): ";
                int custChoice;
                cin >> custChoice;
                cin.ignore();

                if (custChoice < 1 || custChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                Customer* selectedCustomer = customers[custChoice - 1];
                string loanId;
                double amount, rate;
                int tenure;

                cout << "Enter Loan ID: ";
                getline(cin, loanId);
                cout << "Enter Loan Amount: ";
                cin >> amount;
                cout << "Enter Interest Rate (%): ";
                cin >> rate;
                cout << "Enter Tenure (months): ";
                cin >> tenure;
                cin.ignore();

                selectedCustomer->applyForLoan(loanId, amount, rate, tenure);

            } else if (choice == 7) {
                // View Customer Info
                if (customers.empty()) {
                    cout << "No customers available.\n";
                    continue;
                }

                cout << "\nAvailable Customers:\n";
                for (size_t i = 0; i < customers.size(); i++)
                    cout << i + 1 << ". " << customers[i]->getName() << "\n";
                cout << "Select Customer (1-" << customers.size() << "): ";
                int custChoice;
                cin >> custChoice;
                cin.ignore();

                if (custChoice < 1 || custChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                customers[custChoice - 1]->displayInfo();

            } else if (choice == 8) {
                // View Account Statement
                if (customers.empty()) {
                    cout << "No customers available.\n";
                    continue;
                }

                cout << "\nAvailable Customers:\n";
                for (size_t i = 0; i < customers.size(); i++)
                    cout << i + 1 << ". " << customers[i]->getName() << "\n";
                cout << "Select Customer (1-" << customers.size() << "): ";
                int custChoice;
                cin >> custChoice;
                cin.ignore();

                if (custChoice < 1 || custChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                customers[custChoice - 1]->viewAllStatements();

            } else if (choice == 9) {
                // View Customer Loans
                if (customers.empty()) {
                    cout << "No customers available.\n";
                    continue;
                }

                cout << "\nAvailable Customers:\n";
                for (size_t i = 0; i < customers.size(); i++)
                    cout << i + 1 << ". " << customers[i]->getName() << "\n";
                cout << "Select Customer (1-" << customers.size() << "): ";
                int custChoice;
                cin >> custChoice;
                cin.ignore();

                if (custChoice < 1 || custChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                customers[custChoice - 1]->viewLoans();

            } else if (choice == 10) {
                // Approve Loan (Staff)
                if (customers.empty()) {
                    cout << "No customers available.\n";
                    continue;
                }

                cout << "\nAvailable Customers:\n";
                for (size_t i = 0; i < customers.size(); i++)
                    cout << i + 1 << ". " << customers[i]->getName() << "\n";
                cout << "Select Customer (1-" << customers.size() << "): ";
                int custChoice;
                cin >> custChoice;
                cin.ignore();

                if (custChoice < 1 || custChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                string loanId;
                cout << "Enter Loan ID to approve: ";
                getline(cin, loanId);

                staff.approveLoan(*customers[custChoice - 1], loanId);

            } else if (choice == 11) {
                // Apply Interest to Savings
                if (customers.empty()) {
                    cout << "No customers available.\n";
                    continue;
                }

                cout << "\nAvailable Customers:\n";
                for (size_t i = 0; i < customers.size(); i++)
                    cout << i + 1 << ". " << customers[i]->getName() << "\n";
                cout << "Select Customer (1-" << customers.size() << "): ";
                int custChoice;
                cin >> custChoice;
                cin.ignore();

                if (custChoice < 1 || custChoice > (int)customers.size()) {
                    cout << "Invalid choice!\n";
                    continue;
                }

                string accNo;
                cout << "Enter Savings Account Number: ";
                getline(cin, accNo);

                Account* acc = customers[custChoice - 1]->getAccount(accNo);
                if (acc) {
                    SavingsAccount* sa = dynamic_cast<SavingsAccount*>(acc);
                    if (sa)
                        sa->applyInterest();
                    else
                        cout << "This is not a Savings Account!\n";
                } else {
                    cout << "Account not found!\n";
                }

            } else if (choice == 12) {
                // Exit
                cout << "\nThank you for using Banking System. Goodbye!\n";
                for (auto cust : customers)
                    delete cust;
                break;

            } else {
                cout << "Invalid choice! Please try again.\n";
            }
        } catch (const invalid_argument& e) {
            cout << "Error: " << e.what() << "\n";
        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    }

    return 0;
}