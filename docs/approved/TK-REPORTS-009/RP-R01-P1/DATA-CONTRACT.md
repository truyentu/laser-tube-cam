# Reports data contract — PROPOSED V1

Snapshot owns parts(id,name,section,length mm,demand integer) and unique result
IDs(name,placements ordered source IDs,length mm,repeats integer,gap mm,tail mm,
locked,stale). Current/checks are transient and ignored for scope. Revision is
provenance only. Detached snapshot read-only; only review wrapper may seed fixtures.

| Field | Ownership / formula | Unknown / guard |
| --- | --- | --- |
| Requested | source demand | finite integer>=0 |
| Placed | sum occurrences(source,result)×repeats | dangling source rejects snapshot |
| Unplaced | max(0,requested−placed) | overplaced=max(0,placed−requested), explicit warning |
| Count | placed/requested, not stock repeats | target definition; native partial numerator OPEN |
| Stock count | sum result.repeats | positive integer; shared stocks counted once |
| Span per stock | sum source.length + max(0,placements−1)×gap | no geometric/collision acceptance |
| Capacity | stock.length−tail | span<=capacity +0.001mm |
| Remnant per stock | stock.length−span | tail included, never subtract twice |
| Utilization | span/stock.length×100 | per-stock3decimals; no early rounding |
| Total span/remnant/stock length | sum per-stock value×repeats | finite totals |
| Grand utilization | total span / total stock length ×100 | weighted; never mean percentages |
| Contour count / Cutting length / Price / Cut distance | missing producer or semantics | null→Not available, never0 |
| Order / locks / Craft revisions / dirty / checks | preserve exactly | report changes none |

Group by section identity; one stock must contain compatible sections. Different
length stocks within a section remain separate Tube info rows. Keep source IDs
separate even same names. List rows consolidate by source ID, not display name.
Snapshot stale -> no numerical report; empty -> no results; invalid -> explicit
reason; busy -> no open. Do not omit stale rows silently. Fresh locks included.

Numerical fixtures: shared A100+B200 gap2/stock6000 -> span302/remnant5698,
2placed/1stock. repeats:2×L100 gap2/stock6000 repeats3 demand7 -> span202 per
stock,6placed/3stocks,total606/remnant17394,unplaced1. Weighted adds L1000 on
stock2000 -> span1606/stock20000=8.03%,4stocks,remnant18394. Native observed
repeats1:404+302+200=906/18000=5.033333%,6placed,3stocks,remnant17094.
Assertion tolerance0.001. All figures are fixture arithmetic, not CAM acceptance.
