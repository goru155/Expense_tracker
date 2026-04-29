#include<iostream>
#include<vector>
#include<string>
#include<ctime>
#include<algorithm>
#include<map>
#include<fstream>
#include<exception>
using namespace std;

string getCurrentDate(){
    time_t now = time(0);
    tm *ltm = localtime(&now);
    
    string day = to_string(ltm->tm_mday);
    string month = to_string(1 + ltm->tm_mon);
    string year = to_string(1900 + ltm->tm_year);
    
    if(day.length() == 1) day = "0" + day;
    if(month.length() == 1) month = "0" + month;
    
    return day + "/" + month + "/" + year;
}

class InvalidExpenseException : public std::exception {
private:
    std::string message;

public:
    explicit InvalidExpenseException(const std::string& msg) : message(msg) {}

    const char* what() const noexcept override {
        return message.c_str();
    }
};

class Expense{
    private:
        static int totalExpenses;
        int expense_id;
        float amount;
        string category,description,date;
    protected:
        void setExpenseId(int id){
            expense_id = id;    
        }
    public:
        friend ostream& operator<<(ostream &out, const Expense &exp);

        Expense(){
            expense_id = ++totalExpenses;
            amount = 0.0;
            category = "";
            description = "";
            date = getCurrentDate();
        }
        Expense(float amt,string cat,string des,string d){
            expense_id = ++totalExpenses;
            amount = amt;
            category = cat;
            description = des;
            date = d;
        }  
        Expense(const Expense &other){
            expense_id = ++totalExpenses;
            amount = other.amount;
            category = other.category;
            description = other.description;
            date = other.date;
        }
        Expense(float amt,string cat){
            expense_id = ++totalExpenses;
            amount = amt;
            category = cat;
            description = "No description";
            date = getCurrentDate();
        } 

        void setAmount(float amt){
            if(amt < 0){
                throw InvalidExpenseException("Amount cannot be negative!");
            }
            amount = amt;
        }
        void setCategory(string cat){
            if(cat.empty()){
                throw InvalidExpenseException("Category cannot be empty!");
            }
            category = cat;
        }
        void setDate(const std::string& d){
            if(d.length() != 10){
                throw InvalidExpenseException("Invalid date format! Use DD/MM/YYYY");
            }
            date = d;
        }
        void setDescription(string des){
            description = des;
        }

        int getExpenseId() const{
            return expense_id;
        }
        float getAmount() const{
            return amount;
        }
        string getCategory() const{
            return category;
        }
        string getDescription() const{
            return description;
        }
        string getDate() const{
            return date;
        }
        static int getTotalExpenses(){
            return totalExpenses;
        }

        virtual void display() const{
            cout<<"ID: "<< expense_id
                <<" | Amount: "<< amount
                <<" | Category: "<< category
                <<" | Date: "<< date
                <<" | Description: "<< description << endl;
        }
        void display(bool detailed) const{
            if(detailed){
                cout << "╔════════════════════════════════════╗" << endl;
                cout << "  Expense ID      : " << expense_id << endl;
                cout << "  Amount          : ₹" << amount << endl;
                cout << "  Category        : " << category << endl;
                cout << "  Date            : " << date << endl;
                cout << "  Description     : " << description << endl;
                cout << "╚════════════════════════════════════╝" << endl;
            } else {
                display();
            }
        }
        void display(string prefix) const{
            cout<<prefix<<" ID: "<< expense_id 
                <<" | Amount: "<< amount 
                <<" | Category: "<< category << endl; 
        }

        Expense operator+(const Expense &other){
            Expense temp;
            temp.amount = this->amount + other.amount;
            temp.category = "Combined";
            temp.description = this->description + " + " + other.description;
            temp.date = getCurrentDate();
            return temp;
        }

        bool operator==(const Expense &other) const {
            return (amount == other.amount && category == other.category);
        }
        bool operator>(const Expense &other) const {
            return amount > other.amount;
        }
        bool operator<(const Expense &other) const {
            return amount < other.amount;
        }

        // Save to file (append mode)
        void saveToFile(const string& filename) const {
            ofstream outFile(filename, ios::app);
            if(outFile.is_open()) {
                outFile << expense_id << "|"
                        << amount << "|"
                        << category << "|"
                        << description << "|"
                        << date << endl;
                outFile.close();
            } else {
                cout << "Error: Cannot open file for writing!" << endl;
            }
        }

        // Load from file (static method)
        static void loadFromFile(const string& filename, vector<Expense*>& list) {

    std::ifstream inFile(filename);
    if(!inFile){
        cout << "No previous data.\n";
        return;
    }

    string line;
    while(getline(inFile, line)){

        try{
            std::vector<string> tokens;
            size_t pos = 0;

            while((pos = line.find('|')) != string::npos){
                tokens.push_back(line.substr(0, pos));
                line.erase(0, pos + 1);
            }
            tokens.push_back(line);

            if(tokens[0] == "N"){ // Normal
                list.push_back(new Expense(
                    stof(tokens[2]),
                    tokens[3],
                    tokens[4],
                    tokens[5]
                ));
            }
            else if(tokens[0] == "R"){ // Recurring
                list.push_back(new RecurringExpense(
                    stof(tokens[2]),
                    tokens[3],
                    tokens[4],
                    tokens[6]
                ));
            }

        } catch(...) {
            cout << "Skipping invalid line.\n";
        }
    }
}

        ~Expense() = default;
};

int Expense::totalExpenses = 0;

ostream& operator<<(ostream &out, const Expense &exp){
    out << "ID: " << exp.expense_id 
        << " | ₹" << exp.amount 
        << " | " << exp.category 
        << " | " << exp.date;
    return out;
}

class RecurringExpense : public Expense {
    private:
        string frequency;      // "Monthly", "Weekly", "Yearly"
        string nextDueDate;    // When is next payment due
        bool autoPayment;      // Is auto-payment enabled    
    public:
        // Default Constructor
        RecurringExpense() : Expense() {  // Calls base class constructor
            frequency = "Monthly";
            nextDueDate = getCurrentDate();
            autoPayment = false;
        }
        
        // Parameterized Constructor
        RecurringExpense(float amt, string cat, string des, string freq) 
            : Expense(amt, cat) {  // Calls base class constructor
            frequency = freq;
            nextDueDate = calculateNextDue(freq);
            autoPayment = false;
        }
        
        // Full Constructor
        RecurringExpense(float amt, string cat, string des, string d, string freq, bool autoPay)
            : Expense(amt, cat, des, d) {  // Calls base class 4-param constructor
            frequency = freq;
            nextDueDate = calculateNextDue(freq);
            autoPayment = autoPay;
        }
        
        // INLINE FUNCTIONS (defined inside class)
        
        // Inline getter for frequency
        inline string getFrequency() const {
            return frequency;
        }
        
        // Inline getter for next due date
        inline string getNextDueDate() const {
            return nextDueDate;
        }
        
        // Inline getter for auto payment
        inline bool isAutoPayment() const {
            return autoPayment;
        }
        
        // Inline setter for auto payment
        inline void setAutoPayment(bool autoPay) {
            autoPayment = autoPay;
        }
        
        // Helper function to calculate next due date
        string calculateNextDue(string freq){
            // Simple logic: just return current date + description
            // In real app, would add days/months based on frequency
            return getCurrentDate() + " (Next " + freq + ")";
        }
        
        // Override display method (Method Overriding)
        void display() const override {
            Expense::display();
            cout<< "    └─ Recurring: " << frequency
                << " | Next Due: " << nextDueDate
                << " | Auto-Pay: " << (autoPayment ? "Yes" : "No") << endl;
        }
        // Overloaded display with detailed view
    void display(bool detailed) const{
            if(detailed){
                cout << "╔════════════════════════════════════╗" << endl;
                cout << "  RECURRING EXPENSE" << endl;
                cout << "  Expense ID      : " << getExpenseId() << endl;
                cout << "  Amount          : ₹" << getAmount() << endl;
                cout << "  Category        : " << getCategory() << endl;
                cout << "  Date            : " << getDate() << endl;
                cout << "  Description     : " << getDescription() << endl;
                cout << "  Frequency       : " << frequency << endl;
                cout << "  Next Due        : " << nextDueDate << endl;
                cout << "  Auto-Payment    : " << (autoPayment ? "Enabled" : "Disabled") << endl;
                cout << "╚════════════════════════════════════╝" << endl;
            } else {
                display();
            }
        }
};

template<typename T>

T findMax(T arr[], int size) {
    T maxVal = arr[0];
    for(int i = 1; i < size; i++) {
        if(arr[i] > maxVal) {
                maxVal = arr[i];
        }
    }
    return maxVal;
}

void showCategorySummary(const vector<Expense*>& expenseList) {
    std::map<string, float> categoryTotal;

    for(const auto& exp : expenseList){
        categoryTotal[exp->getCategory()] += exp->getAmount();
    }

    cout << "\n--- Category-wise Summary ---\n";
    for(const auto& pair : categoryTotal){
        cout << pair.first << " : ₹" << pair.second << endl;
    }
}

void showTotalExpense(const vector<Expense*>& expenseList) {
    float total = 0;

    std::for_each(expenseList.begin(), expenseList.end(),[&](Expense* e){
        total += e->getAmount();
    });

    cout << "Total Expense: ₹" << total << endl;
}

void countHighExpenses(const vector<Expense*>& expenseList, float limit) {
    int count = std::count_if(expenseList.begin(), expenseList.end(),[&](Expense* e){
                return e->getAmount() > limit;
    });

    cout << "Expenses above ₹" << limit << " : " << count << endl;
}

int main() {
    vector<Expense*> expenseList;
    string filename = "expenses.dat";

    // Load existing data
    cout << "\n=== LOADING DATA ===" << endl;
    Expense::loadFromFile(filename, expenseList);
    cout << "Loaded " << expenseList.size() << " expenses." << endl;

    int choice;
    do {
        cout << "\n╔════════════════════════════════════╗" << endl;
        cout << "     EXPENSE TRACKER - MAIN MENU     " << endl;
        cout << "╚════════════════════════════════════╝" << endl;
        cout << "1. Add New Expense" << endl;
        cout << "2. View All Expenses" << endl;
        cout << "3. Search by Category" << endl;
        cout << "4. Delete Expense" << endl;
        cout << "5. Save to File" << endl;
        cout << "6. Category Summary"<< endl;
        cout << "7. Total Expense"<< endl;
        cout << "8. Count High Expenses"<< endl;
        cout << "9. Exit" << endl;
        cout << "Enter choice: ";
        cin >> choice;

        switch(choice) {
            case 1: {
                cout << "\n1. Normal Expense\n2. Recurring Expense\nChoose type: ";
                int type;
                cin >> type;
                cin.ignore();

                float amt;
                string cat, des;

                cout << "Enter amount: ";
                cin >> amt;
                cin.ignore();

                cout << "Enter category: ";
                getline(cin, cat);

                cout << "Enter description: ";
                getline(cin, des);

                try {
                    if(type == 1){
                        expenseList.push_back(new Expense(amt, cat, des, getCurrentDate()));
                    }else if(type == 2){
                        string freq;
                        cout << "Enter frequency (Monthly/Weekly): ";
                        getline(cin, freq);

                        expenseList.push_back(new RecurringExpense(amt, cat, des, freq));
                    }
                    cout << "Expense added successfully!\n";
                } catch(InvalidExpenseException &e){
                    cout << "Error: " << e.what() << endl;
                }
                break;
            }

            case 2: {
                cout << "\n--- All Expenses ---" << endl;
                if(expenseList.empty()) {
                    cout << "No expenses to display." << endl;
                } else {
                    for(const auto &exp : expenseList){
                        exp->display();  // Calls correct version (runtime polymorphism)
                    }
                    cout << "Total: " << expenseList.size() << " expenses" << endl;
                }
                break;
            }

            case 3: {
                cout << "\n--- Search by Category ---" << endl;
                string searchCat;
                cout << "Enter category to search: ";
                cin.ignore();
                getline(cin, searchCat);

                bool found = false;
                for(const auto &exp : expenseList) {
                    if(exp->getCategory() == searchCat) {
                        exp->display();
                        found = true;
                    }
                }
                if(!found) {
                    cout << "No expenses found in category: " << searchCat << endl;
                }
                break;
            }

            case 4: {
                cout << "\n--- Delete Expense ---" << endl;
                int deleteId;
                cout << "Enter Expense ID to delete: ";
                cin >> deleteId;

                bool found = false;
                for(auto it = expenseList.begin(); it != expenseList.end(); ++it){
                    if((*it)->getExpenseId() == deleteId){
                        delete *it;
                        expenseList.erase(it);
                        cout << "Expense deleted!\n";
                        found = true;
                        break;
                    }
                }
                if(!found) {
                    cout << "Expense with ID " << deleteId << " not found." << endl;
                }
                break;
            }

            case 5: {
                cout << "\n--- Saving to File ---" << endl;
                ofstream outFile(filename, ios::trunc);
                if(outFile.is_open()) {
                    for(const auto &exp : expenseList){
                    // Check if RecurringExpense
                        RecurringExpense* rec = dynamic_cast<RecurringExpense*>(exp);

                        if(rec){
                            outFile << "R|"
                                    << exp->getExpenseId() << "|"
                                    << exp->getAmount() << "|"
                                    << exp->getCategory() << "|"
                                    << exp->getDescription() << "|"
                                    << exp->getDate() << "|"
                                    << rec->getFrequency()
                                    << endl;
                        } else {
                            outFile << "N|"
                                    << exp->getExpenseId() << "|"
                                    << exp->getAmount() << "|"
                                    << exp->getCategory() << "|"
                                    << exp->getDescription() << "|"
                                    << exp->getDate()
                                    << endl;
                        }
                    }
                    outFile.close();
                    cout << "Data saved to " << filename << endl;
                } else {
                    cout << "Error: Cannot open file!" << endl;
                }
                break;
            }

            case 6: {
                cout << "\nSaving before exit..." << endl;
                ofstream outFile(filename, ios::trunc);
                if(outFile.is_open()) {
                    for(const auto &exp : expenseList){
                        outFile << exp->getExpenseId() << "|"
                                << exp->getAmount() << "|"
                                << exp->getCategory() << "|"
                                << exp->getDescription() << "|"
                                << exp->getDate() << endl;
                    }
                    outFile.close();
                }
                cout << "Goodbye!" << endl;
                break;
            }

            case 7:{
                showCategorySummary(expenseList);
                break;
            }

            case 8: {
                showTotalExpense(expenseList);
                break;
            }

            case 9: {
                float limit;
                cout << "Enter limit: ";
                cin >> limit;
                countHighExpenses(expenseList, limit);
                break;
            }

            default:
                cout << "Invalid choice! Try again." << endl;
        }
    } while(choice != 6);

    for(auto exp : expenseList){
        delete exp;
    }
    expenseList.clear();

    return 0;
}