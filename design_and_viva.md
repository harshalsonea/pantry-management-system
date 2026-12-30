# Design and presentation notes

## Problem
A fictional community pantry receives products in batches. Every batch has its own quantity and expiry day. The system must use the earliest usable batches first, refuse incomplete orders without losing stock, and account for every unit.

## Six use cases
1. Receive distinct batch: valid product, nonempty batch, positive whole quantity, future expiry; duplicate rejected.
2. Exclude expiry: a lot is eligible only when expiry day > current day and quantity > 0.
3. Reserve: plan the earliest lots in order, store complete reservation, hold without issuing.
4. Refuse incomplete: discard temporary linked list, log shortfall, no picks or physical changes.
5. Confirm and expire: confirm only valid reserved basket; advance monotonic simulated day and post expired units.
6. Reconcile: aggregate receipts, issues, expiry and stock; verify equality per lot and product.

## Six-month checkpoints
- M1: Rules, screen sketch, ER diagram, database connection, hand calculation.
- M2: Receive lots, heap insert/remove, expiry, correction and six early checks.
- M3: Linked list request preview, shortage and tie tests.
- M4: Atomic confirmation, expiry movement, totals, original acceptance sequence.
- M5: Deadline extension, filtered reports and text exports.
- M6: Large workload, negative tests, clean installation, actual screenshots and defence.

## Explain the code in simple words
- The heap is an array of Lot structures. Parent index is (i-1)/2. Children are 2*i+1 and 2*i+2. The earliest expiry is always at the root. Equal expiry is ordered by lot ID.
- heap_push moves the new lot upward. heap_pop saves root, moves the last element to the root and moves it downward.
- plan_order takes lots from the heap until it has enough units. A Pick node records lot ID and units; next points to the next withdrawal. malloc creates nodes and free_picks releases them.
- If stock is insufficient, the list is freed; the database receives only the failed request record, not any picks or issue.
- The database row in settings is locked at transaction start. Changes commit together, or roll back together.
- Units held for a basket remain physical stock. The Lots view subtracts active held units to show free stock.
- On expiry day we record an EXPIRED movement, set physical units to zero and cancel invalid reserved baskets.
- Totals are loaded from SQL into a C array and checked by lot. Summing them by product independently detects a mismatch.
- MySQL primary and foreign keys link products, lots, requests, picks, movements and corrections. Batch and request key uniqueness prevent repeated submissions.

## Hand trace
Day1 arrival order: B10 exp5, A8 exp3. Heap root becomes A. Day2 ask 12: pop A, take 8; pop B, take 4. Linked list A8 -> B4. Confirm: A0 B6. Ask 7: found 6, refuse; B stays6. Day5 B expires and expiry movement=6. 18=12+6+0.

## Complexity
For n eligible lots, inserting into the heap is O(log n), removing earliest is O(log n), building by n inserts is O(n log n). Preview of k lots is O(k log n) after rebuilding the heap from saved stock. The linked list uses O(k) extra memory. FIFO arrival order is O(1) removal but ignores expiry and can waste early-expiring food. A simple repeated unsorted scan can cost O(kn). Balance uses O(n) memory and a linear pass through totals once SQL returns the aggregated rows.

## Viva prompt
Why can arrival-order issuing lead to waste? A late-arriving lot can expire first. If an earlier-arriving, later-expiring batch is consumed first, the short-dated batch could remain unused. The heap picks expiry first regardless of arrival order.

## Screen sketch
Top: project name and input fields.
Middle: receive, inspect, correct, reserve/confirm/cancel, day advance, balance and report buttons.
Bottom: quantity/expiry display, preview trace, history, validation and operation results.

## Suggested unseen variation
Receive two lots on the same day with the same expiry but different IDs; request less than their combined stock. Check that lower lot ID supplies first. Then reserve another basket, cancel it, and verify free stock returns without altering physical stock.

## Stored correction
Use a lot with physical stock but no issued or reserved picks; read its version in Lot details, change expiry, then inspect corrections table and retry using the old version to show rejection.
