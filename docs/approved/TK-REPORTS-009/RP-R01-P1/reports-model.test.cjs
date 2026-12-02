const assert = require('node:assert/strict');
const {aggregate, fixture} = require('./reports-model.cjs');
const near = (actual, expected) => assert.ok(Math.abs(actual-expected)<0.001, `${actual} != ${expected}`);
let checks=0;
const test=(name,fn)=>{fn(); checks++; console.log('PASS '+name);};
test('shared stock is counted once, with gap and remnant',()=>{
  const x=aggregate(fixture('shared'));
  assert.equal(x.partCount,2);assert.equal(x.stockCount,1);
  near(x.span,302);near(x.remnant,5698);near(x.stockLength,6000);
  assert.deepEqual(x.parts.map(p=>[p.placed,p.unplaced]),[[1,0],[1,0]]);
});
test('repeats multiply placements and stock totals once',()=>{
  const x=aggregate(fixture('repeats'));
  assert.equal(x.partCount,6);assert.equal(x.stockCount,3);
  near(x.rows[0].span,202);near(x.span,606);near(x.remnant,17394);
  assert.equal(x.parts[0].placed,6);assert.equal(x.parts[0].unplaced,1);
});
test('weighted utilization uses total span / total stock length',()=>{
  const x=aggregate(fixture('weighted'));
  near(x.utilization,100*1606/20000);
  assert.equal(x.stockCount,4);near(x.remnant,18394);
});
test('tail is included in remnant and deducted from capacity once',()=>{
  const f=fixture('shared');f.results[0].tail=500;
  const x=aggregate(f);near(x.remnant,5698);near(x.rows[0].capacity,5500);
  f.results[0].tail=5800;
  assert.equal(aggregate(f).status,'invalid');
});
test('current, checks, lock, order and preview do not change all-result scope',()=>{
  const f=fixture('native'); const before=aggregate(f);
  f.current=-1;f.selectedResults=[0];f.results[1].locked=true;f.results[0].order=[6,5,4,3,2,1];
  const after=aggregate(f);
  assert.deepEqual([after.stockCount,after.partCount,after.span],[before.stockCount,before.partCount,before.span]);
  assert.equal(after.rows.length,3);assert.equal(after.parts.length,3);
});
test('aggregation is read-only, including nested placement arrays',()=>{
  const f=fixture('native'); const before=JSON.stringify(f);aggregate(f);assert.equal(JSON.stringify(f),before);
});
test('stale result blocks report numbers; no misleading fresh totals',()=>{
  const f=fixture('native');f.results[0].stale=true;
  const x=aggregate(f);assert.equal(x.status,'stale');assert.equal(x.stockCount,null);assert.deepEqual(x.rows,[]);
});
test('empty results have no report; no current is still all results',()=>{
  assert.equal(aggregate(fixture('empty')).status,'empty');
  const f=fixture('native');f.current=-1;assert.equal(aggregate(f).stockCount,3);
});
test('malformed, nonfinite and dangling ownership is rejected atomically',()=>{
  for(const mutate of [f=>f.results[0].length=NaN,f=>f.results[0].repeats=0,f=>f.results[0].placements=[99],f=>f.results.push({...f.results[0]}),f=>f.parts[0].demand=-1]){
    const f=fixture('native');mutate(f);assert.equal(aggregate(f).status,'invalid');
  }
});
test('unknown geometry / price fields stay null',()=>{
  const x=aggregate(fixture('native'));assert.equal(x.rows[0].cuttingLength,null);assert.equal(x.rows[0].price,null);
  near(x.rows[0].utilization,6.733333);near(x.rows[1].utilization,5.033333);
  assert.deepEqual(x.groups.map(g=>[g.section,g.parts.length,g.stockCount]),[['Circle D100 · t2',2,2],['Circle D80 · t2',1,1]]);
});
console.log(`${checks} meaningful aggregation checks PASS`);
