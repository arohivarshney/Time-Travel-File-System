# Time-Travel-File-System

A C++-based file monitoring and version control application that automatically tracks file changes, creates backups, maintains version history, and detects suspicious bursts of file modifications.

## Overview

The Time-Travel File System is designed to protect files against accidental modifications and provide a way to recover previous versions.

It continuously monitors a selected directory, saves backup copies whenever file contents change, and records backup metadata in a MySQL database.

It also includes a basic ransomware-like activity detection mechanism that identifies unusually frequent file changes.

## Features

- **Real-Time File Monitoring:** Monitors files in the `watched` directory using periodic scanning.
- **Automatic Version Backups:** Creates backup copies whenever a file is created or modified.
- **Duplicate Backup Prevention:** Compares file contents to avoid storing identical versions repeatedly.
- **Version History:** Lists previously saved versions of a file.
- **File Restoration:** Allows users to restore an earlier version.
- **Ransomware Activity Detection:** Generates a warning when 10 file changes are detected within 60 seconds.
- **MySQL Integration:** Stores metadata about saved versions, including filenames, backup paths, file sizes, and timestamps.

## Technologies Used

- C++
- C++17
- Standard Template Library (STL)
- C++ Filesystem Library
- Multithreading (`std::thread`)
- MySQL 8.0
- MySQL Command-Line Client

## Project Structure

```text
Time-Travel-File-System/
│
├── main.cpp
│
├── watched/
│   └── Files being monitored
│
└── history/
    └── Automatic backup copies
```

The `history` directory is created automatically when the program saves its first backup. The `watched` directory must exist before running the application.

## Database Structure

The application uses a MySQL database named `timetravel`.

It contains a table called `file_logs` with the following columns:

| Column | Description |
|---|---|
| id | Unique record ID |
| file_name | Original filename |
| saved_copy | Backup file location |
| size_bytes | Size of the saved file |
| changed_at | Backup timestamp |

The database stores backup metadata, while the actual file contents remain in the `history` directory.

## Installation and Setup

### Requirements

- Windows
- C++ compiler supporting C++17
- MySQL Server 8.0
- MySQL Command-Line Client

### 1. Configure MySQL

Create a MySQL login path named `ttfs`:

```cmd
mysql_config_editor set --login-path=ttfs --host=localhost --user=root --password
```

Enter your MySQL root password when prompted.

Test the connection:

```cmd
mysql --login-path=ttfs -e "SELECT 1;"
```

### 2. Compile the Project

Open the project directory in VS Code and run:

```powershell
g++ -std=c++17 main.cpp -o main
```

### 3. Run the Application

```powershell
.\main.exe
```

The application automatically initializes the database and starts monitoring the `watched` directory.

## Available Commands

### View Version History

```powershell
.\main.exe log notes.txt
```

Displays all saved versions of `notes.txt`.

### Restore an Older Version

```powershell
.\main.exe restore notes.txt 1798091175915.txt
```

Restores the specified backup version.

Replace the example filename with an actual version filename from your history.

## Ransomware Detection

The application maintains a rolling record of detected file changes.

When 10 or more genuine content changes are detected within 60 seconds, it displays a warning:

```text
!!! WARNING: MANY FILES CHANGING !!!
!!! POSSIBLE RANSOMWARE ACTIVITY !!!
```

This is a basic heuristic for demonstrating suspicious activity detection. It is not a complete ransomware detection or prevention system.

## Limitations

- Uses periodic directory scanning rather than operating-system-level file notifications.
- Detects new and modified files, but does not currently track deletions.
- Ransomware detection is based on a simple change-count threshold and may produce false positives.
- Actual file backups are stored locally and are not protected against deletion of the entire project directory.
- The command-line history and restore commands currently target files directly under `watched`.

## Future Improvements

- Graphical user interface.
- Detection of file deletion and mass renaming.
- More advanced ransomware activity analysis.
- Search and filtering of backup records through MySQL.
- Improved backup security and recovery mechanisms.
- Support for nested file restoration.

## Author

Developed as a C++ project exploring file systems, file versioning, monitoring, database integration, and basic security mechanisms.
