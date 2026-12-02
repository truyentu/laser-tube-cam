(() => {
  'use strict';
  const $ = id => document.getElementById(id);
  const params = new URLSearchParams(location.search);
  const fixture = params.get('state') || 'form';
  let mode = 'form', writes = 0;
  const audit = () => $('demo-audit').textContent = `dirty=true; savedRevision=1; authoringRevision=2; writes=${writes}`;
  const summary = scope => {
    const first = 'Result 1 · Circle D100 · t2 · Nest 1\n1 placement × 1 repeat; contour order: 1 → 2\nStock: 6000 mm · Spacing: 2 mm · Reserved tail: 0 mm\nUsed span: 100 mm · Remnant: 5900 mm';
    const current = 'Result 2 · Circle D100 · t2 · Nest 1\n2 placements × 1 repeat; contour order: 1 → 2 → 3 → 4\nStock: 6000 mm · Spacing: 2 mm · Reserved tail: 0 mm\nUsed span: 202 mm · Remnant: 5798 mm';
    return `MACHINE-NEUTRAL CAM JOB — .ltcp\nRequested name: ${$('filename').value}\nScope: ${scope === 'all' ? 'All results' : 'Current result'}\nResults: ${scope === 'all' ? 2 : 1}\n\n${scope === 'all' ? first + '\n\n' : ''}${current}\n\nIncludes validated chart paths, surface normals and layer intent.\nNo machine connection.`;
  };
  function formError(text) {
    $('export-dialog').classList.add('form-error');
    $('form-error').textContent = text; $('form-error').hidden = false;
  }
  function preview() {
    if (!/^[^<>:"/\\|?*\x00-\x1f]+\.ltcp$/i.test($('filename').value.trim())) {
      formError('Use a filename ending in .ltcp (no path).'); return;
    }
    if ($('scope').value === 'checked') {
      formError('Select at least one non-empty nesting result.'); return;
    }
    mode = 'preview'; $('export-dialog').className = 'preview';
    $('form').hidden = true; $('form-error').hidden = true; $('preview-body').hidden = false;
    $('export-title').textContent = $('heading').textContent = 'Export review preview';
    $('subtitle').textContent = 'Validated machine-neutral CAM job · no file written yet';
    $('summary').textContent = summary($('scope').value);
    $('confirm').textContent = 'Done'; $('confirm').classList.remove('primary-button');
    $('write').hidden = false; $('footnote').textContent = 'Preview only · no file written';
  }
  function status(kind) {
    $('preview-body').classList.add('has-status');
    $('preview-error').hidden = true; $('receipt').hidden = true;
    if (kind === 'success') {
      writes = 1; audit();
      $('subtitle').textContent = 'Wrote machine-neutral CAM job';
      $('receipt').textContent = `File: ${$('path').value}\nBytes: 43,210 · Project save state unchanged.`;
      $('receipt').hidden = false; $('footnote').textContent = 'Export complete';
    } else {
      $('preview-error').textContent = kind === 'context-changed'
        ? 'Context changed — reopen this dialog. No file was written.'
        : 'Could not commit file. Existing file was preserved. Choose another destination or retry.';
      $('preview-error').hidden = false;
      if (kind === 'context-changed') $('write').disabled = true;
    }
  }
  function close() {
    if (mode === 'busy') return;
    $('export-dialog').hidden = true; $('shade').hidden = true; audit();
  }
  $('form').onsubmit = event => { event.preventDefault(); preview(); };
  $('confirm').onclick = () => mode === 'form' ? preview() : close();
  $('cancel').onclick = $('export-close').onclick = close;
  $('write').onclick = () => { $('destination').hidden = false; };
  $('destination-cancel').onclick = () => { $('destination').hidden = true; audit(); };
  $('destination-save').onclick = () => {
    const path = $('path').value.trim();
    if (!path.toLowerCase().endsWith('.ltcp')) { $('path').setCustomValidity('Choose a .ltcp destination.'); $('path').reportValidity(); return; }
    $('destination').hidden = true; status('success');
  };
  document.addEventListener('keydown', event => {
    if (event.key !== 'Escape') return;
    if (!$('destination').hidden) { $('destination').hidden = true; audit(); }
    else close();
  });
  if (fixture !== 'form' && fixture !== 'unchecked' && fixture !== 'unsupported') {
    $('scope').value = fixture === 'all' ? 'all' : 'current'; preview();
  }
  if (fixture === 'unchecked') { $('scope').value = 'checked'; preview(); }
  if (fixture === 'unsupported') formError('Unsupported path — part-a / contour 3: accepted geometry cannot produce a validated CAM job. No file was written.');
  if (fixture === 'write-error' || fixture === 'success' || fixture === 'context-changed') status(fixture);
  if (fixture === 'busy') {
    mode = 'busy'; $('write').textContent = 'Writing…';
    for (const id of ['write', 'confirm', 'cancel', 'export-close']) $(id).disabled = true;
    $('footnote').textContent = 'Writing the validated snapshot';
  }
  if (fixture === 'destination') $('destination').hidden = false;
  audit();
  if (params.get('audit') === '1') {
    $('demo-audit').hidden = false;
    $('demo-audit').style.cssText = 'position:fixed;left:0;bottom:0;width:100%;padding:5px;background:#222;color:white;font:12px monospace;z-index:9';
  }
})();
