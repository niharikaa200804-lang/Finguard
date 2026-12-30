
# FinGuard – Personal Expense Tracker

FinGuard is a C-based personal expense tracking application developed as a B.Tech Information Technology mini project. It helps users record expenses, manage budgets, search transactions, and generate monthly financial reports.

## Features

- Add and view expenses
- Set and check budgets
- Search expenses
- Generate monthly reports
- Browser-based dashboard
- Command-line interface
- Store expense and budget data in text files

## Technologies Used

- C Programming
- HTML
- CSS
- JavaScript
- Windows Winsock API

## Project Structure

```text
FinGuard/
├── web/
│   └── index.html
├── main.c
├── server.c
├── config.yaml
├── .gitignore
└── README.md
```

## How to Run

### 1. Compile the command-line application

```bash
gcc main.c -o FinGuard.exe
```

### 2. Run the application

```bash
.\FinGuard.exe
```

### 3. Compile the web server

```bash
gcc server.c -o FinGuardServer.exe -lws2_32
```

### 4. Start the web server

```bash
.\FinGuardServer.exe
```

### 5. Open the dashboard

Visit:

```text
http://127.0.0.1:8080
```

## Data Storage

- `expenses.txt` stores expense records locally.
- `budget.txt` stores the web dashboard's budget value.

These local data files are excluded from GitHub to protect personal information.

## Developer

Developed as a B.Tech Information Technology mini project.
