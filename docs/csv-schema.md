# Occupancy CSV schema

## v1 (frozen)

Produced by `aisle_load::write_csv` and `warehouse::write_csv`, consumed by the
Vision SDK aisle-occupancy example. It will not change; a later version gets a
new name and its own section here.

- Header exactly `minute,A,B,C,D`.
- 8–60 data rows; `minute` starts at 0 and increases by 1.
- Each of A–D is an integer from 0 to 10: requests inside that aisle at the end
  of the minute. Requests waiting upstream are not included.
- The data is synthetic and describes no real site.
