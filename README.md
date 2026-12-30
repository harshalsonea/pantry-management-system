# S27 Pantry Manager | Food Donation Inventory

A basic **C + MySQL 8.4 Windows desktop application**, based on student project 27, pages 177–182 of the assignment.

## 1. What the app does

| Module | Actions | C structure |
|---|---|---|
| Lots | Receive whole units, exclude lots when the expiry day starts, inspect, correct expiry | Array-based min-heap ordered by expiry then lot ID |
| Orders | Preview earliest eligible lots, reject insufficient requests, reserve a basket, confirm or cancel | Singly linked list of planned withdrawals |
| Balance | Issue stock, post expiry losses, reconcile each lot and each product | Array of running totals |
| Reports | Expiry losses, shortfalls and movement history | Product filter, records, summary, text file export |

Fictional sample products: 1 = rice, 2 = dal, 3 = biscuits; quantities are whole packets. Days are integer simulation days, not real food safety guidance. Expiry day is exclusive. The deadline is inclusive. A reservation holds stock without deducting physical units; a later confirmation deducts units and records movements. When the day advances, invalid baskets are cancelled and expired stock is posted. No partial order is issued. A unique request key prevents duplicate submissions. All changes happen in transactions.

## 2. Setup MySQL Workbench

1. Start the local MySQL 8.4 server and open MySQL Workbench using your administrator connection (normally root, port 3306).
2. Open `sql/schema.sql` and run all statements. Then open and run `sql/seed.sql`.
3. If you already created the local account `c_app`, run:

```sql
GRANT SELECT, INSERT, UPDATE, DELETE ON s27_pantry.* TO 'c_app'@'localhost';
```

If it does not exist, run the following after replacing the placeholder:

```sql
CREATE USER 'c_app'@'localhost' IDENTIFIED BY 'REPLACE_WITH_YOUR_OWN_PASSWORD';
GRANT SELECT, INSERT, UPDATE, DELETE ON s27_pantry.* TO 'c_app'@'localhost';
```

Do not use the placeholder as your actual password. Do not save your password in source code or commit it. Test the connection in Workbench. Confirm the tables:

```sql
USE s27_pantry;
SHOW TABLES;
SELECT * FROM products;
```

## 3. Compile in VS Code on Windows

Extract the entire ZIP. Open the `S27_pantry` folder in VS Code. Choose Terminal > New Terminal. Use Command Prompt (CMD) or PowerShell.

Requirements: GCC MinGW-w64 (64 bit), a compatible MySQL C client SDK and DLL (64 bit), MySQL Server 8.4.

Check GCC:

```cmd
gcc --version
```

Find the actual folder containing `mysql.h` and the import library for `libmysql.dll`. The paths below are common examples; change them to match your computer. In CMD:

```cmd
set "MYSQL_INC=C:\Program Files\MySQL\MySQL Server 8.4\include"
set "MYSQL_LIB=C:\Program Files\MySQL\MySQL Server 8.4\lib"
build.bat
```

Or in PowerShell:

```powershell
$env:MYSQL_INC="C:\Program Files\MySQL\MySQL Server 8.4\include"
$env:MYSQL_LIB="C:\Program Files\MySQL\MySQL Server 8.4\lib"
.\build.bat
```

The production build command inside the script is:

```cmd
gcc -std=c11 -Iinclude -I"%MYSQL_INC%" src\main.c src\ui.c src\db.c src\input.c src\lots.c src\orders.c src\balance.c src\structures.c -L"%MYSQL_LIB%" -lmysql -luser32 -lgdi32 -mwindows -o bin\S27_pantry.exe
```

If the linker cannot find mysql, check that the corresponding MinGW import library is available. If your compatible client provides only the DLL, MinGW can often link the DLL directly: replace `-L"%MYSQL_LIB%" -lmysql` with the full quoted DLL path. The client DLL and any dependencies must be beside the executable or on PATH. Do not mix a 32-bit client with a 64-bit compiler. Adjust the build script if your folders differ.

## 4. Run

Set your app account credentials for the current terminal session (replace the placeholder). In PowerShell:

```powershell
$env:PANTRY_USER="c_app"
$env:PANTRY_PASSWORD="YOUR_ACTUAL_PASSWORD"
.\bin\S27_pantry.exe
```

In CMD:

```cmd
set "PANTRY_USER=c_app"
set "PANTRY_PASSWORD=YOUR_ACTUAL_PASSWORD"
bin\S27_pantry.exe
```

For the first milestone, run `bin\test_connection.exe` (or `.\bin\test_connection.exe` in PowerShell); it prints the selected database and one seeded product.

Production database defaults to s27_pantry. Never set PANTRY_DB to the test database during the normal demo. The home screen shows current day, balance and saved orders. Click Help for control instructions. Database data survives an app restart. Error messages appear in the lower panel.

## 5. PDF acceptance demo (fresh practice database)

Start on day 1, with no lots or requests. Use the product ID 1 throughout.

| Step | Form values and button | Expected output |
|---|---|---|
| A | Batch A, quantity 8, expiry 3 -> Receive lot | 8 units received |
| B | Batch B, quantity 10, expiry 5 -> Receive lot | 10 units received |
| C | New day 2 -> Advance day | Day 2 |
| D | Quantity 12, expiry/deadline 2, request key 101 -> Reserve / preview | linked list: A: 8, B: 4 |
| E | Key 101 -> Confirm collection | 12 issued, 6 physical units left |
| F | Quantity 7, deadline 2, request key 102 -> Reserve / preview | shortfall, 6 still available |
| G | New day 5 -> Advance day | remaining six expire |
| H | Close and reopen; product 1 -> Reconcile | received 18 = issued 12 + expired 6 + available 0 |

Click Lots by expiry or Lots by ID to inspect quantities; use Lot details and lot ID to see version. Click report buttons to create text exports in the current working directory. Execute `sql/verify.sql` in Workbench and compare results. Never rerun the demo on already-used day 5 data: use a fresh practice database or the test schema.

Reservation deadline extension: reserve a basket and advance past its deadline; it becomes CANCELLED. Also advance to a picked lot's expiry day before collection; the whole basket is cancelled. Reusing its key is rejected, so use a new key to retry.

Correction: select a lot with no prior issue or active reservation, enter its ID, version and new future expiry; click Correct expiry. The corrections table holds old/new expiry and day. A stale version or expired/empty lot is rejected. Cancellation is the correction route for uncollected baskets.

## 6. Tests

`run_tests.bat` runs the three separate core executables. They require no connection. See docs/core_test_results.txt for actual output from Linux GCC.

For the integration suite, run `sql/test_setup.sql` using Workbench root. It creates **s27_pantry_test**, separate from the normal database. Grant the app account the same CRUD privileges on that schema:

```sql
GRANT SELECT, INSERT, UPDATE, DELETE ON s27_pantry_test.* TO 'c_app'@'localhost';
```

In CMD:

```cmd
set PANTRY_DB=s27_pantry_test
bin\test_integration.exe
set PANTRY_DB=
```

In PowerShell:

```powershell
$env:PANTRY_DB="s27_pantry_test"
.\bin\test_integration.exe
Remove-Item Env:PANTRY_DB
```

The integration suite **clears records only in the test schema** and runs T12, T15–T28. It writes report files to the working directory. T28 performs 400 lots and 1,000 requests; it can take time. T29 and T30 require manual second-machine and full regression evidence. Do not claim these tests passed until you actually run them. See docs/test_plan.md.

## 7. Project structure

- src/main.c - one production main
- src/ui.c - Win32 GUI (optional terminal fallback on Linux)
- src/db.c - connection, prepared writes, transaction helpers
- src/input.c - input validation
- src/lots.c - receiving, corrections, listing and details
- src/orders.c - loading heap, reserving, issuing and cancelling
- src/balance.c - expiry, reconciliation, reports
- src/structures.c - beginner-friendly heap, linked list and totals algorithms
- include/ - data types and declarations
- sql/ - schema, seed, verification and isolated test schema
- tests/ - three standalone core test mains and one DB integration test main
- docs/ - design, demo/test plan, source count and test evidence

## 8. Known limitations and assumptions

- Windows GUI code and live MySQL integration were not executed in the authoring environment. You must compile against your actual MySQL C client, run the integration suite, and collect screenshots on Windows.
- The heap supports up to 5,000 eligible lots per product, far beyond 400-lot requirement. The GUI limits individual numeric entries to 1,000,000. Product IDs are seeded; product creation is outside scope.
- Reports filter by product; text exports overwrite the previous file with the same report name.
- A single application day row serializes transactions; direct manual edits in Workbench bypass app rules. Do not edit production stock manually.
- Prepared statements bind values for writes; SELECT filters are validated integer IDs, and fixed sorting choices are used.
- The assignment's 500,000-line request is explicitly flagged unrealistic in its guide. This project does not pad source; docs/line_count.txt reports the actual counts. Confirm the required count with your instructor.
- The optional Linux console mode is for development and not the final Windows GUI. The full Windows UI and performance, failure/recovery, and clean install evidence still need verification.
