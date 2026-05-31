#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <vector>
#include <sstream>

using namespace std;

HANDLE hSerial;

void connectESP32() {
    hSerial = CreateFile(
        "\\\\.\\COM3",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hSerial == INVALID_HANDLE_VALUE) {
        cout << "Error opening COM port 3! Check if Arduino Serial Monitor is closed.\n";
        exit(0);
    }

    DCB dcb = {0};
    dcb.DCBlength = sizeof(dcb);
    GetCommState(hSerial, &dcb);

    dcb.BaudRate = CBR_115200;
    dcb.ByteSize = 8;
    dcb.StopBits = ONESTOPBIT;
    dcb.Parity = NOPARITY;

    SetCommState(hSerial, &dcb);
}

string getESP32Key() {
    DWORD written;
    char req = 'R';

    WriteFile(hSerial, &req, 1, &written, NULL);

    char buffer[50] = {0};
    DWORD read;

    ReadFile(hSerial, buffer, 49, &read, NULL);

    string result(buffer);
    
    while (!result.empty()) {
        char lastChar = result[result.length() - 1];
        if (lastChar == '\r' || lastChar == '\n' || lastChar == ' ') {
            result.erase(result.length() - 1, 1);
        } else {
            break;
        }
    }
    return result;
}

void initializeDatabase() {
    ifstream file("database.csv");

    if (!file) {
        ofstream newFile("database.csv");
        newFile << "ID,Medicine,Expiry,Stock,Price\n";
        newFile.close();
    }
    file.close();
}

bool isUnique(string id) {
    ifstream file("database.csv");
    string line;

    while (getline(file, line)) {
        if (line.find(id + ",") == 0) {
            file.close();
            return false;
        }
    }
    file.close();
    return true;
}

void appendRecord(string data) {
    ofstream file("database.csv", ios::app);
    file << data << endl;
    file.close();
}

void addMedicine() {
    string id;
    string medicine;
    string expiry;
    string stock;
    string price;

    cout << "Enter ID: ";
    cin >> id;

    if (!isUnique(id)) {
        cout << "ID Already Exists!\n";
        return;
    }

    cout << "Enter Medicine: ";
    cin >> medicine;

    cout << "Enter Expiry: ";
    cin >> expiry;

    cout << "Enter Stock: ";
    cin >> stock;

    cout << "Enter Price: ";
    cin >> price;

    string data = id + "," + medicine + "," + expiry + "," + stock + "," + price;
    appendRecord(data);

    cout << "Medicine Added Successfully!\n";
}

// Helper function to calculate Levenshtein Distance (C++98 implementation)
int getLevenshteinDistance(const string& s1, const string& s2) {
    int len1 = s1.length();
    int len2 = s2.length();
    
    vector<vector<int> > matrix(len1 + 1, vector<int>(len2 + 1));

    for (int i = 0; i <= len1; ++i) matrix[i][0] = i;
    for (int j = 0; j <= len2; ++j) matrix[0][j] = j;

    for (int i = 1; i <= len1; ++i) {
        for (int j = 1; j <= len2; ++j) {
            int cost = (s1[i - 1] == s2[j - 1]) ? 0 : 1;
            matrix[i][j] = min(min(matrix[i - 1][j] + 1, matrix[i][j - 1] + 1), matrix[i - 1][j - 1] + cost);
        }
    }
    return matrix[len1][len2];
}

// Helper function to extract medicine name from a raw CSV string record
string getMedicineNameFromLine(string line) {
    stringstream ss(line);
    string item, medName;
    getline(ss, item, ','); // Skip ID
    getline(ss, medName, ','); // Get Medicine Name
    return medName;
}

void searchByMedicineName(string medicineName) {
    ifstream file("database.csv");
    string line;
    bool exactFound = false;

    string lowerSearch = medicineName;
    transform(lowerSearch.begin(), lowerSearch.end(), lowerSearch.begin(), ::tolower);

    // Dynamic lists to hold close matches if an exact match isn't found
    vector<string> suggestions;

    cout << "\n========== SEARCH RESULTS ==========\n";

    string header;
    if (getline(file, header)) {}

    while (getline(file, line)) {
        while (!line.empty()) {
            char lastChar = line[line.length() - 1];
            if (lastChar == '\r' || lastChar == '\n' || lastChar == ' ') {
                line.erase(line.length() - 1, 1);
            } else {
                break;
            }
        }

        if (line.empty()) continue;

        string currentMedName = getMedicineNameFromLine(line);
        string lowerMedName = currentMedName;
        transform(lowerMedName.begin(), lowerMedName.end(), lowerMedName.begin(), ::tolower);

        // 1. Check for exact or partial substring fit
        if (lowerMedName.find(lowerSearch) != string::npos) {
            cout << line << endl;
            exactFound = true;
        } 
        else {
            // 2. If no exact match, calculate spelling distance threshold (fuzzy matching)
            int distance = getLevenshteinDistance(lowerSearch, lowerMedName);
            
            // Allow up to 2 typos, relative to length size
            int maxAllowedTypos = max(1, (int)(lowerMedName.length() * 0.4)); 
            if (distance <= maxAllowedTypos) {
                suggestions.push_back(line);
            }
        }
    }

    // If nothing found perfectly but we have typos matches, display them!
    if (!exactFound) {
        if (!suggestions.empty()) {
            cout << "Medicine exact match not found. Did you mean:\n";
            cout << "------------------------------------\n";
            for (size_t i = 0; i < suggestions.size(); ++i) {
                cout << suggestions[i] << endl;
            }
        } else {
            cout << "Medicine Not Found!\n";
        }
    }
    cout << "====================================\n";

    file.close();
}

void updateRecord(string id, string newData) {
    ifstream file("database.csv");
    ofstream temp("temp.csv");
    string line;

    while (getline(file, line)) {
        if (line.find(id + ",") == 0) {
            temp << newData << endl;
        } else {
            temp << line << endl;
        }
    }

    file.close();
    temp.close();

    remove("database.csv");
    rename("temp.csv", "database.csv");

    cout << "Record Updated Successfully!\n";
}

void deleteRecord(string id) {
    ifstream file("database.csv");
    ofstream temp("temp.csv");
    string line;

    while (getline(file, line)) {
        if (line.find(id + ",") != 0) {
            temp << line << endl;
        }
    }

    file.close();
    temp.close();

    remove("database.csv");
    rename("temp.csv", "database.csv");

    cout << "Record Deleted Successfully!\n";
}

void displayAllRecords() {
    ifstream file("database.csv");
    string line;

    cout << "\n========== DATABASE ==========\n";
    while (getline(file, line)) {
        cout << line << endl;
    }
    file.close();
}

int main() {
    initializeDatabase();
    connectESP32();

    int choice;

    while (true) {
        cout << "\n=============================\n";
        cout << " SMART PHARMACY SYSTEM\n";
        cout << "=============================\n";

        cout << "1. Add Medicine\n";
        cout << "2. Search Medicine By Name\n";
        cout << "3. Update Medicine (By ID)\n";
        cout << "4. Delete Medicine (By ID)\n";
        cout << "5. Display All Medicines\n";
        cout << "6. Search Using ESP32 (By Name)\n";
        cout << "7. Exit\n";

        cout << "Enter Choice: ";
        cin >> choice;

        cin.ignore(1000, '\n'); 

        if (choice == 1) {
            addMedicine();
        }
        else if (choice == 2) {
            string name;
            cout << "Enter Medicine Name: ";
            getline(cin, name);
            searchByMedicineName(name);
        }
        else if (choice == 3) {
            string id;
            string newData;

            cout << "Enter ID to Update: ";
            cin >> id;
            cin.ignore(1000, '\n');

            cout << "Enter New Data:\n";
            cout << "Format:\n";
            cout << "ID,Medicine,Expiry,Stock,Price\n";
            getline(cin, newData);

            updateRecord(id, newData);
        }
        else if (choice == 4) {
            string id;

            cout << "Enter ID to Delete: ";
            cin >> id;

            deleteRecord(id);
        }
        else if (choice == 5) {
            displayAllRecords();
        }
        else if (choice == 6) {
            string key = getESP32Key();
            cout << "ESP32 Sent Name: " << key << endl;
            searchByMedicineName(key);
        }
        else if (choice == 7) {
            break;
        }
    }

    CloseHandle(hSerial);
    return 0;
}
