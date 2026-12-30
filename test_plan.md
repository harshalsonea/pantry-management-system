# Test evidence plan

Build: S27 starter release. Core tests were run with Linux GCC, see core_test_results.txt. The full database and Windows tests require the student's machine. No Windows screenshots or live database results are claimed. T12 and T15–T28 are implemented in test_integration.c; start with a fresh test schema. Record actual outcomes and screenshots when run.

| ID | Input / procedure | Expected | Status before local run |
|---|---|---|---|
| T01 | Receive 8 exp3, 10 exp5; heap test | Lot 1 at root | Core PASS; DB receive also T15 |
| T02 | Expiry 3, day 3 | Not eligible | Core PASS |
| T03 | Request 12 day2 | 8 then 4 | Core PASS |
| T04 | Request 19, available 18 | Preview discarded | Core PASS |
| T05 | 18 received,12 issued,6 expired | Reconciled | Core PASS; actual posting T18 pending |
| T06 | Incorrect running total | Detect discrepancy | Core PASS |
| T07 | Empty batch/number | Reject | Core PASS |
| T08 | Decimal and alphabetic numbers | Reject | Core PASS |
| T09 | 1 and 0 units | Accept 1, reject 0 | Core PASS |
| T10 | 1,000,000 units and full heap | Accept maximum, reject extra lot | Core PASS |
| T11 | 1,000,001 units | Reject | Core PASS |
| T12 | Duplicate product/batch A | Reject, no extra receipt | Pending DB |
| T13 | Two lots same expiry, IDs 5 and 2 | ID 2 first | Core PASS |
| T14 | Preview on expiry day | No picks | Core PASS; UI cancellation T26/T27 pending |
| T15 | A8/B10 on day1 | Total 18 | Pending DB |
| T16 | Issue 12 on day2 | A8+B4; six remain | Pending DB |
| T17 | Request 7 | SHORTFALL, six remain | Pending DB |
| T18 | Advance day5 and reconnect | 18=12+6+0 | Pending DB |
| T19 | Close DB and reopen | Saved day and requests | Pending DB |
| T20 | Repeat issue/request | No duplicate movements | Pending DB |
| T21 | Correct expiry twice with same old version | Audit and stale rejection | Pending DB |
| T22 | Insert lot then deliberate FK error | Rollback removes new lot | Pending DB |
| T23 | Expiry report product1 | Six units lost, text export | Pending DB |
| T24 | Shortfall report product1 | One missing unit, text export | Pending DB |
| T25 | Movements report product1 | 36 movement units, text export | Pending DB |
| T26 | Reserve, pass deadline | CANCELLED, collection rejected | Pending DB |
| T27 | Reserve, advance to expiry | CANCELLED, no expired issue | Pending DB |
| T28 | 400 lots, 1,000 requests, 50 expired lots | 1000 issued, 50 expired lots, no expired issue, product 2 stock 50 | Pending DB |
| T29 | Extract ZIP on second Windows PC, build, import / restore DB, launch | Clean GUI build and saved data | Manual pending |
| T30 | Rebuild, run all test executables, rerun original demo and one unseen variation | All expected results match | Manual pending |

Additional manual checks: keyboard tab navigation, resizing, empty reports, actual disconnect during save (stop a separate practice server only, not shared service), reload after failure, duplicate click, compare independent verify.sql results. Never stop anyone else's database. Take Windows screenshots of the home screen, basket preview, refusal, reconciliation and Workbench query result.

Evidence record template:

Case ID: ___
Build and machine: ___
Starting state: ___
Steps: ___
Expected: ___
Actual: ___
PASS / FAIL: ___
Screenshot/file path: ___
