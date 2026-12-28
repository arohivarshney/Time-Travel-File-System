
#include <chrono>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <thread>

using namespace std;
namespace fs = filesystem;

// Read the entire contents of a file
string readFile(const fs::path& file) {
    ifstream in(file, ios::binary);

    if (!in) {
        cerr << "Could not read file: " << file << endl;
        return "";
    }

    return string(istreambuf_iterator<char>(in), {});
}

// Windows compatibility for popen and pclose
#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

// Send SQL commands to MySQL
void runSQL(const string& sql) {
    FILE* pipe = popen("mysql --login-path=ttfs", "w");

    if (!pipe) {
        cerr << "Could not start MySQL." << endl;
        return;
    }

    fputs(sql.c_str(), pipe);

    int result = pclose(pipe);

    if (result != 0) {
        cerr << "MySQL operation failed." << endl;
    }
}

// Convert text into hexadecimal SQL format
string sqlText(const string& text) {
    const char* digits = "0123456789ABCDEF";

    string out = "X'";

    for (unsigned char c : text) {
        out += digits[c / 16];
        out += digits[c % 16];
    }

    return out + "'";
}

// Create the database and table
void setupDatabase() {
    string sql =
        "CREATE DATABASE IF NOT EXISTS timetravel;"

        "CREATE TABLE IF NOT EXISTS timetravel.file_logs ("
        "id INT AUTO_INCREMENT PRIMARY KEY,"
        "file_name VARCHAR(255) NOT NULL,"
        "saved_copy VARCHAR(500) NOT NULL UNIQUE,"
        "size_bytes BIGINT NOT NULL,"
        "changed_at DATETIME(3) NOT NULL"
        ");";

    runSQL(sql);

    cout << "MySQL database setup completed." << endl;
}

// Store backup information in MySQL
void logChange(const fs::path& file, const fs::path& copy) {
    string name = fs::relative(file, "watched").generic_string();

    string sql =
        "INSERT IGNORE INTO timetravel.file_logs "
        "(file_name, saved_copy, size_bytes, changed_at) VALUES ("
        + sqlText(name) + ", "
        + sqlText(copy.generic_string()) + ", "
        + to_string(fs::file_size(copy)) + ", "
        "NOW(3));";

    runSQL(sql);
}

// Save a new version only if the content has changed
bool saveVersion(const fs::path& file) {
    fs::path folder =
        fs::path("history") / fs::relative(file, "watched");

    fs::create_directories(folder);

    fs::path latest;

    // Find the latest saved version
    for (const auto& entry : fs::directory_iterator(folder)) {
        if (!entry.is_regular_file()) {
            continue;
        }

        if (latest.empty() ||
            entry.path().filename() > latest.filename()) {
            latest = entry.path();
        }
    }

    // Avoid duplicate backups
    if (!latest.empty() && readFile(latest) == readFile(file)) {
        return false;
    }

    // Generate a timestamp for the backup
    auto now = chrono::system_clock::now().time_since_epoch();

    auto ms = chrono::duration_cast<chrono::milliseconds>(now).count();

    string filename =
        to_string(ms) + file.extension().string();

    fs::path copy = folder / filename;

    // Avoid filename collisions
    int suffix = 1;

    while (fs::exists(copy)) {
        copy = folder /
            (to_string(ms) + "_" + to_string(suffix)
             + file.extension().string());

        suffix++;
    }

    fs::copy_file(file, copy);

    cout << "Saved: " << copy << endl;

    // Record backup information in MySQL
    logChange(file, copy);

    return true;
}

// Display saved versions
void showLog(const string& name) {
    fs::path folder = fs::path("history") / name;

    if (!fs::exists(folder)) {
        cout << "No history for " << name << endl;
        return;
    }

    set<string> versions;

    for (const auto& entry : fs::directory_iterator(folder)) {
        if (entry.is_regular_file()) {
            versions.insert(entry.path().filename().string());
        }
    }

    cout << "Version history of " << name << ":" << endl;

    for (const auto& version : versions) {
        cout << version << endl;
    }
}

// Restore an older version
void restore(const string& name, const string& version) {
    fs::path old = fs::path("history") / name / version;

    fs::path target = fs::path("watched") / name;

    if (!fs::is_regular_file(old)) {
        cout << "Version not found." << endl;
        return;
    }

    fs::create_directories(target.parent_path());

    fs::copy_file(
        old,
        target,
        fs::copy_options::overwrite_existing
    );

    cout << "Restored " << name << endl;
}

// Detect a burst of file changes
void checkAlarm(
    deque<chrono::steady_clock::time_point>& changes
) {
    auto now = chrono::steady_clock::now();

    changes.push_back(now);

    // Remove changes older than 60 seconds
    while (!changes.empty() &&
           now - changes.front() > chrono::seconds(60)) {
        changes.pop_front();
    }

    // Trigger warning after 10 changes
    if (changes.size() >= 10) {
        cout << endl;
        cout << "!!! WARNING: MANY FILES CHANGING !!!" << endl;
        cout << "!!! POSSIBLE RANSOMWARE ACTIVITY !!!" << endl;
        cout << endl;

        changes.clear();
    }
}

int main(int argc, char* argv[]) {

    string command = argc > 1 ? argv[1] : "";

    // View file history
    if (command == "log" && argc == 3) {
        showLog(argv[2]);
        return 0;
    }

    // Restore a previous version
    if (command == "restore" && argc == 4) {
        restore(argv[2], argv[3]);
        return 0;
    }

    cout << "================================" << endl;
    cout << "     TIME-TRAVEL FILE SYSTEM    " << endl;
    cout << "================================" << endl;

    map<fs::path, fs::file_time_type> lastSeen;

    deque<chrono::steady_clock::time_point> changes;

    // Initialize MySQL
    setupDatabase();

    // Save the starting version of every file
    for (const auto& entry :
         fs::recursive_directory_iterator("watched")) {

        if (entry.is_regular_file()) {
            lastSeen[entry.path()] = entry.last_write_time();

            saveVersion(entry.path());
        }
    }

    cout << endl << "Monitoring started..." << endl;

    // Continuously monitor the watched folder
    while (true) {

        this_thread::sleep_for(chrono::seconds(2));

        for (const auto& entry :
             fs::recursive_directory_iterator("watched")) {

            if (!entry.is_regular_file()) {
                continue;
            }

            fs::path file = entry.path();

            auto time = entry.last_write_time();

            // Detect new or modified files
            if (lastSeen.count(file) == 0 ||
                lastSeen[file] != time) {

                lastSeen[file] = time;

                if (saveVersion(file)) {
                    checkAlarm(changes);
                }
            }
        }
    }

    return 0;
}
