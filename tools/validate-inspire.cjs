// Validate the reusable package; this does not evaluate an agent's behavior.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const root = path.resolve(process.argv[2] || 'docs/skills/inspire');
const expected = ['SKILL.md', 'agents/openai.yaml', 'references/visual-workflow.md',
  'references/approval-and-handoff.md', 'references/helpers.md', 'assets/PROJECT_GUIDE.md', 'assets/SPEC.md', 'assets/REVIEW.html',
  'assets/VIEWER.html', 'assets/viewer.css', 'assets/viewer.js', 'scripts/inspire.mjs', 'scripts/project.mjs', 'scripts/pdf.py', 'scripts/capture.mjs', 'scripts/requirements.txt'];
for (const file of expected) assert.ok(fs.existsSync(path.join(root, file)), `Missing package file: ${file}`);
const skill = fs.readFileSync(path.join(root, 'SKILL.md'), 'utf8');
const front = skill.match(/^---\r?\n([\s\S]*?)\r?\n---(?:\r?\n|$)/);
assert.ok(front, 'Missing YAML frontmatter');
const fields = Object.fromEntries(front[1].split(/\r?\n/).map(line => {
  const pair = line.match(/^([a-z-]+):\s*(.+)$/);
  assert.ok(pair, 'Use simple scalar frontmatter');
  return [pair[1], pair[2].replace(/^"|"$/g, '')];
}));
assert.equal(fields.name, 'inspire');
assert.deepEqual(Object.keys(fields).sort(), ['description', 'name']);
assert.ok(fields.description.length > 30 && fields.description.length <= 1024);
assert.ok(!/[<>]/.test(fields.description));
assert.ok(skill.split(/\r?\n/).length < 220, 'Entrypoint should remain concise');
for (const file of expected.filter(f => f.endsWith('.md'))) {
  const full = path.join(root, file);
  const content = fs.readFileSync(full, 'utf8');
  assert.ok(!content.includes('\uFFFD'), `Broken text encoding: ${file}`);
  assert.ok(!/[A-Z]:[\\/]/.test(content), `Machine-specific absolute path: ${file}`);
  assert.ok(!/^\s*\[TODO:/m.test(content), `Unfinished scaffold: ${file}`);
  for (const match of content.matchAll(/\]\(([^)]+)\)/g)) {
    const href = match[1];
    if (/^(https?:|#)/.test(href) || href.includes('{{')) continue;
    const target = path.resolve(path.dirname(full), href.split('#')[0]);
    assert.ok(target.startsWith(root + path.sep), `Reference escapes package: ${href}`);
    assert.ok(fs.existsSync(target), `Broken package reference: ${file} -> ${href}`);
  }
}
const metadata = fs.readFileSync(path.join(root, 'agents/openai.yaml'), 'utf8');
assert.ok(metadata.includes('$inspire'), 'Default prompt must name the skill');
const short = metadata.match(/short_description: "([^"]+)"/);
assert.ok(short && short[1].length >= 25 && short[1].length <= 64, 'Invalid short description');
assert.ok(!metadata.includes('allow_implicit_invocation: false'), 'Implicit selection was not disabled by user');
const html = fs.readFileSync(path.join(root, 'assets/REVIEW.html'), 'utf8');
assert.ok(!/<script|https?:\/\//i.test(html), 'Comparison template should stay local and script-free');
const tokens = [...new Set(html.match(/\{\{[A-Z_]+\}\}/g))].sort();
assert.deepEqual(tokens, ['{{DRAFT_IMAGE_URL}}', '{{DRAFT_URL}}', '{{FUNCTION_MAP_URL}}',
  '{{REVIEW_NOTE}}', '{{SCREEN_TITLE}}', '{{SOURCE_IMAGE_URL}}', '{{SOURCE_LABEL}}', '{{SOURCE_PAGE_URL}}', '{{STATUS}}'].sort());
console.log(JSON.stringify({status:'PASS', files:expected.length, checks:'metadata, local references, encoding, portability, template contract'}, null, 2));
