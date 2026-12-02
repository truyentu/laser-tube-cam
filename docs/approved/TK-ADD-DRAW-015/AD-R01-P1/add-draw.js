/* AD-R01-P1 — 100% TubeKit-inspired Add Part, Standard/Wrap Wizards & Smart Draw (Draw part)
 * Local interactive review target; preserves inherited MM-R02-P2 / VW-R01-P1 shell bytes.
 */
(() => {
  'use strict';

  const $ = (id) => document.getElementById(id);
  const qs = new URLSearchParams(location.search);
  const initialState = qs.get('state') || '';

  // SVG Icons matching native EmpowerTubekit
  const ICONS = {
    addFile: `<svg viewBox="0 0 24 24"><polygon points="4,8 14,4 20,7 10,11" fill="#f39c4d" stroke="#8a4412" stroke-width="1"/><polygon points="9,11 15,8.5 15,15 9,17.5" fill="#c96522"/><polygon points="4,16 14,12 20,15 10,19" fill="#e07b2d" stroke="#7d3b0e" stroke-width="1"/></svg>`,
    addStd: `<svg viewBox="0 0 24 24" fill="none" stroke-width="1.8"><circle cx="7" cy="7" r="3.8" stroke="#53b92b"/><rect x="13" y="3.5" width="7.5" height="7" rx="1" stroke="#49b628"/><rect x="3.5" y="13.5" width="6.5" height="7" rx="1" stroke="#2c7be5"/><rect x="12.5" y="14" width="8.5" height="6" rx="3" stroke="#e5532c"/></svg>`,
    addWrap: `<svg viewBox="0 0 24 24"><ellipse cx="16.5" cy="8.5" rx="4.5" ry="3.2" fill="#bfc5cc" stroke="#6d757d"/><path d="M5,14 L14,6.5 L19,11 L10,18.5 Z" fill="#b4bcc4" stroke="#6d757d" stroke-width="0.9"/><ellipse cx="7.5" cy="16.2" rx="4.2" ry="3" fill="#5b636b" stroke="#444"/><path d="M8,12 C11,8 14,14 17,9.5" fill="none" stroke="#37b24d" stroke-width="2"/></svg>`,
    drawPart: `<svg viewBox="0 0 24 24"><polygon points="15,4 20,9 9,20 4,20 4,15" fill="#ffd43b" stroke="#b8860b" stroke-width="1.2"/><polygon points="15,4 20,9 18,11 13,6" fill="#ffa8a8"/><polygon points="4,20 7.5,19.5 4.5,16.5" fill="#495057"/></svg>`,
    railing: `<svg viewBox="0 0 24 24" fill="none" stroke="#1c7ed6" stroke-width="1.8"><path d="M3,5 V20 M21,5 V20 M3,8 H21 M3,17 H21"/><path d="M7.5,8 V17 M12,8 V17 M16.5,8 V17" stroke-width="1.4"/></svg>`,
    quickCreate: `<svg viewBox="0 0 24 24"><polygon points="13,2 5,13 11,13 9,22 19,10 13,10" fill="#fa5252" stroke="#c92a2a" stroke-width="1"/></svg>`,
    stairRailing: `<svg viewBox="0 0 24 24"><polygon points="3,18 13,12 21,15 11,21" fill="#868e96" stroke="#495057" stroke-width="0.9"/><path d="M5,17 V9 L14,3 V11 M9.5,14 V6 M18,14 V6 L11,10 V19" fill="none" stroke="#1971c2" stroke-width="1.6"/></svg>`,

    qatNew: `<svg viewBox="0 0 16 16"><path d="M3,1 H10 L13,4 V15 H3 Z" fill="#f8f9fa" stroke="#adb5bd"/><polygon points="10,1 13,4 10,4" fill="#ced4da"/></svg>`,
    qatOpen: `<svg viewBox="0 0 16 16"><path d="M1,4 H6 L7.5,5.5 H14 V13.5 H1 Z" fill="#fcc419" stroke="#e67700" stroke-width="0.8"/></svg>`,
    qatSave: `<svg viewBox="0 0 16 16"><rect x="2" y="2" width="12" height="12" rx="1" fill="#748ffc" stroke="#dce4ff" stroke-width="0.9"/><rect x="4.5" y="2" width="6.5" height="4.5" fill="#f8f9fa"/><rect x="4" y="9" width="8" height="5" fill="#e9ecef"/></svg>`,
    qatUndo: `<svg viewBox="0 0 16 16" fill="none" stroke="#ffffff" stroke-width="1.8"><path d="M13,11 C13,6.5 8,5.5 4,8"/><polyline points="4,4.5 3.5,8.2 7.2,8.8"/></svg>`,
    qatRedo: `<svg viewBox="0 0 16 16" fill="none" stroke="#ffffff" stroke-width="1.8"><path d="M3,11 C3,6.5 8,5.5 12,8"/><polyline points="12,4.5 12.5,8.2 8.8,8.8"/></svg>`,

    ribMain: `<svg viewBox="0 0 32 32"><path d="M6,21 L19,7 C21,5.5 25,8.5 24,11 L11,25 Z" fill="#adb5bd" stroke="#343a40" stroke-width="1.2"/><ellipse cx="8.5" cy="23" rx="4.2" ry="3" transform="rotate(-35 8.5 23)" fill="#ced4da" stroke="#343a40" stroke-width="1.2"/><ellipse cx="8.5" cy="23" rx="2.3" ry="1.6" transform="rotate(-35 8.5 23)" fill="#868e96"/></svg>`,
    ribBranch: `<svg viewBox="0 0 32 32" fill="none" stroke="#2b3035" stroke-width="1.3"><path d="M6,21 L20,7 L23,10 L9,24 Z" fill="#ced4da"/><path d="M11,24 L25,10 L28,13 L14,27 Z" fill="#adb5bd"/><circle cx="7.5" cy="22.5" r="2" fill="#e9ecef"/><circle cx="12.5" cy="25.5" r="2" fill="#e9ecef"/></svg>`,
    ribVGroove: `<svg viewBox="0 0 32 32"><rect x="4" y="13" width="24" height="11" fill="#adb5bd" stroke="#5c636a" stroke-width="1"/><polygon points="4,8 28,8 16,21" fill="#18d218" stroke="#0c850c" stroke-width="1"/></svg>`,
    ribCut: `<svg viewBox="0 0 32 32"><polygon points="6,11 26,13 26,23 6,21" fill="#12b812"/><path d="M9,23 L16,7 L25,9 L18,25 Z" fill="#868e96" stroke="#495057" stroke-width="1.1"/><ellipse cx="13.5" cy="24" rx="4.5" ry="2.2" fill="#adb5bd" stroke="#495057"/></svg>`,
    ribConfirm: `<svg viewBox="0 0 32 32" fill="none" stroke="#15a615" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"><polyline points="6,17 13,24 26,8"/></svg>`,
    ribView: `<svg viewBox="0 0 32 32"><polygon points="16,4 25,8.5 25,18.5 16,23 7,18.5 7,8.5" fill="#74e3f5" stroke="#1598ad" stroke-width="1.3"/><path d="M16,4 V13.5 M16,13.5 L25,8.5 M16,13.5 L7,8.5" stroke="#ffffff" stroke-width="1.2"/><path d="M5,22 C9,28 23,28 27,22" fill="none" stroke="#3bc9db" stroke-width="1.8"/></svg>`,

    profIcon: (kind) => {
      if (kind === 'angle' || kind === 'hr-angle') return `<svg viewBox="0 0 18 18"><path d="M4,14 L10,7 L12,7 L7,13 L13,13 L12,15 L4,15 Z" fill="#777"/><polyline points="4,10 4,15 9,15" fill="none" stroke="#16d616" stroke-width="2"/></svg>`;
      if (kind === 'u' || kind === 'hr-u' || kind === 'c') return `<svg viewBox="0 0 18 18"><polygon points="4,14 9,6 15,6 10,14" fill="#777"/><polyline points="4,15 4,10 10,10 10,15" fill="none" stroke="#16d616" stroke-width="1.8"/></svg>`;
      if (kind === 'h') return `<svg viewBox="0 0 18 18"><polygon points="4,12 9,5 15,5 10,12" fill="#777"/><path d="M3,10 H9 M6,10 V15 M3,15 H9" fill="none" stroke="#16d616" stroke-width="1.8"/></svg>`;
      if (kind === 't') return `<svg viewBox="0 0 18 18"><polygon points="4,11 10,5 16,5 10,11" fill="#777"/><path d="M3,10 H10 M6.5,10 V16" fill="none" stroke="#16d616" stroke-width="2"/></svg>`;
      return `<svg viewBox="0 0 18 18"><polygon points="3,12 10,4 15,7 8,15" fill="#777"/><ellipse cx="5.5" cy="13.5" rx="3" ry="2" fill="#16d616"/></svg>`;
    },
    vgIcon: (kind) => {
      if (kind === 'left90') return `<svg viewBox="0 0 18 18"><rect x="2" y="9" width="14" height="6" fill="#aaa"/><path d="M4,5 H8 C8,10 10,12 13,13 H4 Z" fill="#14d214"/></svg>`;
      if (kind === 'right90') return `<svg viewBox="0 0 18 18"><rect x="2" y="9" width="14" height="6" fill="#aaa"/><path d="M14,5 H10 C10,10 8,12 5,13 H14 Z" fill="#14d214"/></svg>`;
      if (kind === 'cutbottom') return `<svg viewBox="0 0 18 18"><rect x="2" y="8" width="14" height="7" fill="#aaa"/><polygon points="3,5 15,5 10.5,12 10.5,15 7.5,15 7.5,12" fill="#14d214"/></svg>`;
      return `<svg viewBox="0 0 18 18"><rect x="2" y="8" width="14" height="7" fill="#aaa"/><polygon points="2,5 16,5 9,14" fill="#14d214"/></svg>`;
    },
    cubeIcon: (face) => `<svg viewBox="0 0 18 18"><rect x="3" y="4" width="10" height="10" fill="${face === 'full' || face === 'rear' ? '#16a316' : '#fff'}" stroke="#555" stroke-width="1"/><polygon points="3,4 6,2 16,2 13,4" fill="${face === 'top' ? '#16a316' : '#e9ecef'}" stroke="#555" stroke-width="0.8"/><polygon points="13,4 16,2 16,12 13,14" fill="${face === 'right' ? '#16a316' : '#dee2e6'}" stroke="#555" stroke-width="0.8"/>${face === 'front' ? '<rect x="3" y="4" width="4" height="10" fill="#16a316"/>' : ''}${face === 'bottom' ? '<rect x="3" y="11" width="10" height="3" fill="#16a316"/>' : ''}${face === 'left' ? '<rect x="3" y="4" width="3" height="10" fill="#16a316"/>' : ''}</svg>`
  };

  // All 12 Main tube profiles matching live TubeKit
  const MAIN_PROFILES = [
    { key: 'circle', menu: 'Circle', typeLabel: 'Circle', icon: 'tube', rows: [['Dia(D)', '60 mm'], ['Thickness (d)', '2 mm']], len: '100 mm' },
    { key: 'rect', menu: 'Rectangle', typeLabel: 'Rectangle', icon: 'tube', rows: [['Width(w)', '60 mm'], ['Height (H)', '40 mm'], ['Corner radius ...', '3 mm'], ['Thickness (d)', '2 mm']], len: '100 mm' },
    { key: 'waist', menu: 'Waist shape', typeLabel: 'Oblate', icon: 'tube', rows: [['Width(w)', '40 mm'], ['Height (H)', '20 mm'], ['Thickness (d)', '2 mm']], len: '100 mm' },
    { key: 'ellipse', menu: 'Ellipse', typeLabel: 'Ellipse', icon: 'tube', rows: [['Height(h)', '20 mm'], ['Width(w)', '40 mm'], ['Thickness (d)', '2 mm']], len: '100 mm' },
    { key: 'angle', menu: 'Angle steel', typeLabel: 'Angle steel', icon: 'angle', rows: [['Width(w)', '50 mm'], ['Height (H)', '50 mm'], ['Thickness (d)', '5 mm']], len: '100 mm' },
    { key: 'u', menu: 'U steel', typeLabel: 'U steel', icon: 'u', rows: [['Width(w)', '80 mm'], ['Height (H)', '40 mm'], ['Thickness (d)', '5 mm']], len: '100 mm' },
    { key: 'hr-angle', menu: 'Hot-rolled angle steel', typeLabel: 'Hot-rolled angle st...', icon: 'hr-angle', rows: [['Width(w)', '50 mm'], ['Height (H)', '50 mm'], ['Thickness (d)', '5 mm'], ['Radius r1', '10 mm'], ['Radius r2', '2 mm']], len: '100 mm' },
    { key: 'hr-u', menu: 'Hot-rolled U steel', typeLabel: 'Hot-rolled U steel', icon: 'hr-u', rows: [['Width(w)', '80 mm'], ['Height (H)', '40 mm'], ['Web thicknes...', '5 mm'], ['Radius r1', '10 mm'], ['Radius r2', '2 mm'], ['Flange slope (...', '0.1']], len: '100 mm' },
    { key: 'flat', menu: 'Flat steel', typeLabel: 'Flat steel', icon: 'tube', rows: [['Width(w)', '100 mm'], ['Height (H)', '5 mm']], len: '100 mm' },
    { key: 'h', menu: 'H steel', typeLabel: 'H steel', icon: 'h', rows: [['Width(w)', '100 mm'], ['Height (H)', '100 mm'], ['Corner radius ...', '5 mm'], ['Thickness (d1)', '8'], ['Thickness (d2)', '8']], len: '100 mm' },
    { key: 'c', menu: 'C steel', typeLabel: 'C steel', icon: 'c', rows: [['Width(w)', '100 mm'], ['Height (H)', '50 mm'], ['Corner radius ...', '5 mm'], ['Thickness (d)', '2 mm'], ['Flange length ...', '45']], len: '100 mm' },
    { key: 't', menu: 'T steel', typeLabel: 'T steel', icon: 't', rows: [['Width(w)', '400 mm'], ['Height (H)', '200 mm'], ['Corner radius ...', '1 mm'], ['Thickness (d1)', '18'], ['Thickness (d2)', '28']], len: '100 mm' }
  ];

  // All 6 V-groove extrusion cut types matching live TubeKit
  const VGROOVE_TYPES = [
    { key: 'sharp', menu: 'Sharp V-groove', icon: 'sharp', rows: [['Mark', false], ['V groove an...', '90 °'], ['Offset cut', false], ['F/M joint', false]], pos: [['Bottom dista...', '1 mm'], ['Distance to t...', '0 mm'], ['Distance fro...', '-39 mm'], ['V-groove Y r...', '0']] },
    { key: 'round', menu: 'Round V-groove', icon: 'sharp', rows: [['Mark', false], ['Bend r', '1 mm'], ['V groove an...', '90 °'], ['Bend k -factor', '0.62'], ['Use default ...', false], ['Offset cut', false], ['F/M joint', false]], pos: [['Bottom dista...', '1 mm'], ['Distance to t...', '0 mm'], ['Distance fro...', '-39.27 mm'], ['V-groove Y r...', '0']] },
    { key: 'left90', menu: 'Left 90 °V groove', icon: 'left90', rows: [['Mark', false], ['Bend k -factor', '0.62'], ['Use default ...', false], ['Offset cut', false]], pos: [['Bottom dista...', '1 mm'], ['Distance to t...', '0 mm'], ['V-groove Y r...', '0']] },
    { key: 'right90', menu: 'Right 90 °V groove', icon: 'right90', rows: [['Mark', false], ['Bend k -factor', '0.62'], ['Use default ...', false], ['Offset cut', false]], pos: [['Bottom dista...', '1 mm'], ['Distance to t...', '0 mm'], ['V-groove Y r...', '0']] },
    { key: 'cutbottom', menu: 'Cut bottom V-groove', icon: 'cutbottom', rows: [['Mark', false], ['Bottom cut', true], ['Left angle (A)', '45'], ['Right angle (B)', '45'], ['Bottom inner...', '0.1 mm'], ['Bottom inner...', '0.1 mm'], ['Bottom side ...', '0.1 mm']], pos: [['Bottom dista...', '1 mm'], ['Distance to t...', '0 mm'], ['Distance fro...', '0 mm'], ['V-groove Y r...', '0']] },
    { key: 'release', menu: 'Bottom release hole', icon: 'sharp', rows: [['Mark', false], ['Bottom cut', false], ['Left angle (A)', '45'], ['Right angle (B)', '45'], ['Arc release ...', false], ['Release hole...', '1 mm'], ['Release hole...', '1 mm'], ['Chamfer (r)', '0.5 mm']], pos: [['Bottom dista...', '2 mm'], ['Distance to t...', '0 mm'], ['Distance fro...', '-38 mm'], ['V-groove Y r...', '0']] }
  ];

  // Application state
  const st = {
    emptyLibrary: false,
    drawnCardCommitted: false,
    addPopupOpen: false,
    wizard: null, // { mode: 'std'|'wrap', page: 0|1|2, shape: 'rect'|'square'|'circle'|'ellipse'|'stadium', dxfLoaded: bool }
    drawOpen: false,
    drawPopup: null, // 'main'|'branch'|'vgroove'|'cut'|'view'|'tree'
    baseCommitted: false,
    baseKey: 'rect',
    features: [], // { name, kind, sub, hidden }
    selectedNode: 'root', // 'root' | 'base' | index
    activeTool: null, // { cat: 'main'|'branch'|'vgroove'|'arc'|'cut', sub: string, arrayOn: bool, scrolled: bool }
    nestedModalOpen: false,
    nestedHoleKind: 'circle',
    camera: 'full'
  };

  function applyPresetState(name) {
    // Reset clean
    st.emptyLibrary = false;
    st.drawnCardCommitted = false;
    st.addPopupOpen = false;
    st.wizard = null;
    st.drawOpen = false;
    st.drawPopup = null;
    st.baseCommitted = false;
    st.baseKey = 'rect';
    st.features = [];
    st.selectedNode = 'root';
    st.activeTool = null;
    st.nestedModalOpen = false;

    if (!name) return;

    if (name === 'empty-sidebar' || name === 'add-popup' || name.startsWith('wrap-') || name.startsWith('std-')) {
      st.emptyLibrary = true;
      window.CVReview?.context('empty');
    }
    if (name === 'add-popup') {
      st.addPopupOpen = true;
    } else if (name === 'std-chooser') {
      st.wizard = { mode: 'std', page: 0, shape: 'square', dxfLoaded: false };
    } else if (name === 'std-ends') {
      st.wizard = { mode: 'std', page: 2, shape: 'square', dxfLoaded: false };
    } else if (name === 'wrap-chooser') {
      st.wizard = { mode: 'wrap', page: 0, shape: 'rect', dxfLoaded: false };
    } else if (name === 'wrap-section') {
      st.wizard = { mode: 'wrap', page: 1, shape: 'rect', dxfLoaded: false };
    } else if (name === 'wrap-params') {
      st.wizard = { mode: 'wrap', page: 2, shape: 'rect', dxfLoaded: true };
    } else if (name === 'draw-empty') {
      st.drawOpen = true;
    } else if (name === 'draw-main-menu') {
      st.drawOpen = true;
      st.drawPopup = 'main';
    } else if (name === 'draw-main-rect') {
      st.drawOpen = true;
      st.activeTool = { cat: 'main', sub: 'rect' };
    } else if (name === 'draw-main-csteel') {
      st.drawOpen = true;
      st.activeTool = { cat: 'main', sub: 'c' };
    } else if (name === 'draw-branch-menu') {
      st.drawOpen = true;
      st.baseCommitted = true;
      st.baseKey = 'rect';
      st.drawPopup = 'branch';
    } else if (name === 'draw-branch-cut-array') {
      st.drawOpen = true;
      st.baseCommitted = true;
      st.baseKey = 'rect';
      st.activeTool = { cat: 'branch', sub: 'rect', arrayOn: true, scrolled: true };
    } else if (name === 'draw-nested-holes') {
      st.drawOpen = true;
      st.baseCommitted = true;
      st.baseKey = 'rect';
      st.nestedModalOpen = true;
      st.nestedHoleKind = 'circle';
    } else if (name === 'draw-vgroove-menu') {
      st.drawOpen = true;
      st.baseCommitted = true;
      st.baseKey = 'rect';
      st.features = [{ name: 'Extrusion cut--Circle', kind: 'branch', sub: 'circle', hidden: false }];
      st.drawPopup = 'vgroove';
    } else if (name === 'draw-vgroove-round') {
      st.drawOpen = true;
      st.baseCommitted = true;
      st.baseKey = 'rect';
      st.features = [
        { name: 'Extrusion cut--Circle', kind: 'branch', sub: 'circle', hidden: false },
        { name: 'Extrusion cut--Sharp V-groove', kind: 'vgroove', sub: 'sharp', hidden: false }
      ];
      st.activeTool = { cat: 'vgroove', sub: 'round' };
    } else if (name === 'draw-vgroove-cutbottom') {
      st.drawOpen = true;
      st.baseCommitted = true;
      st.baseKey = 'rect';
      st.activeTool = { cat: 'vgroove', sub: 'cutbottom' };
    } else if (name === 'draw-cut-menu') {
      st.drawOpen = true;
      st.baseCommitted = true;
      st.baseKey = 'rect';
      st.features = [
        { name: 'Extrusion cut--Circle', kind: 'branch', sub: 'circle', hidden: false },
        { name: 'Extrusion cut--Sharp V-groove', kind: 'vgroove', sub: 'sharp', hidden: false }
      ];
      st.drawPopup = 'cut';
    } else if (name === 'draw-cut-arc') {
      st.drawOpen = true;
      st.baseCommitted = true;
      st.baseKey = 'rect';
      st.features = [
        { name: 'Extrusion cut--Circle', kind: 'branch', sub: 'circle', hidden: false },
        { name: 'Extrusion cut--Sharp V-groove', kind: 'vgroove', sub: 'sharp', hidden: false }
      ];
      st.activeTool = { cat: 'arc', sub: 'arc' };
    } else if (name === 'draw-cut-plane') {
      st.drawOpen = true;
      st.baseCommitted = true;
      st.baseKey = 'rect';
      st.features = [
        { name: 'Extrusion cut--Circle', kind: 'branch', sub: 'circle', hidden: false },
        { name: 'Extrusion cut--Sharp V-groove', kind: 'vgroove', sub: 'sharp', hidden: false }
      ];
      st.selectedNode = 0;
      st.activeTool = { cat: 'cut', sub: 'cut' };
      st.drawPopup = 'tree';
    } else if (name === 'draw-view-menu') {
      st.drawOpen = true;
      st.drawPopup = 'view';
    } else if (name === 'confirmed-part-card') {
      st.drawnCardCommitted = true;
      window.CVReview?.context('part');
    }
  }

  function renderSchematicSvg() {
    if (!st.activeTool) return '';
    const { cat, sub } = st.activeTool;

    if (cat === 'main') {
      if (sub === 'circle') {
        return `<svg viewBox="0 0 240 146"><circle cx="120" cy="73" r="46" fill="none" stroke="#666" stroke-width="1.3"/><circle cx="120" cy="73" r="33" fill="none" stroke="#666" stroke-width="1.3"/><line x1="87" y1="40" x2="153" y2="106" stroke="#1c2d7a" stroke-width="1"/><text x="116" y="76" font-size="12" fill="#222">D</text><line x1="153" y1="73" x2="166" y2="73" stroke="#1c2d7a" stroke-width="1.2"/><text x="171" y="77" font-size="12" fill="#222">d</text></svg>`;
      }
      if (sub === 'c') {
        return `<svg viewBox="0 0 240 146" fill="none" stroke="#666" stroke-width="1.3"><path d="M68,120 H98 V109 H79 V47 H161 V109 H142 V120 H172 Q178,120 178,114 V42 Q178,36 172,36 H68 Q62,36 62,42 V114 Q62,120 68,120 Z"/><g stroke="#1c2d7a" stroke-width="1"><line x1="62" y1="22" x2="178" y2="22"/><line x1="62" y1="15" x2="62" y2="33"/><line x1="178" y1="15" x2="178" y2="33"/><line x1="46" y1="36" x2="46" y2="120"/><line x1="62" y1="133" x2="98" y2="133"/><line x1="168" y1="54" x2="176" y2="41"/></g><g fill="#222" stroke="none" font-size="12"><text x="116" y="18">w</text><text x="34" y="82">h</text><text x="77" y="143">b</text><text x="118" y="118">d</text><text x="155" y="66">r</text></g></svg>`;
      }
      if (sub === 'angle' || sub === 'hr-angle') {
        return `<svg viewBox="0 0 240 146" fill="none" stroke="#666" stroke-width="1.3"><path d="M68,26 H86 V104 H168 V120 H68 Z"/><g stroke="#1c2d7a" stroke-width="1"><line x1="50" y1="26" x2="50" y2="120"/><line x1="68" y1="134" x2="168" y2="134"/><line x1="68" y1="18" x2="86" y2="18"/></g><g fill="#222" stroke="none" font-size="12"><text x="38" y="76">h</text><text x="115" y="144">w</text><text x="74" y="14">d</text></g></svg>`;
      }
      if (sub === 'u' || sub === 'hr-u') {
        return `<svg viewBox="0 0 240 146" fill="none" stroke="#666" stroke-width="1.3"><path d="M66,34 H174 V118 H158 V50 H82 V118 H66 Z"/><g stroke="#1c2d7a" stroke-width="1"><line x1="66" y1="22" x2="174" y2="22"/><line x1="48" y1="34" x2="48" y2="118"/></g><g fill="#222" stroke="none" font-size="12"><text x="116" y="18">w</text><text x="36" y="80">h</text><text x="71" y="134">d</text></g></svg>`;
      }
      if (sub === 'h' || sub === 't') {
        return `<svg viewBox="0 0 240 146" fill="none" stroke="#666" stroke-width="1.3"><path d="M66,32 H174 V46 H128 V102 H174 V116 H66 V102 H112 V46 H66 Z"/><g stroke="#1c2d7a" stroke-width="1"><line x1="66" y1="20" x2="174" y2="20"/><line x1="48" y1="32" x2="48" y2="116"/></g><g fill="#222" stroke="none" font-size="12"><text x="116" y="16">w</text><text x="36" y="78">h</text><text x="178" y="43">d1</text><text x="132" y="79">d2</text></g></svg>`;
      }
      // Default Rectangle / Waist / Ellipse / Flat
      return `<svg viewBox="0 0 240 146" fill="none"><rect x="68" y="38" width="104" height="76" rx="16" stroke="#666" stroke-width="1.3"/><rect x="84" y="53" width="72" height="46" rx="8" stroke="#666" stroke-width="1.3"/><g stroke="#1c2d7a" stroke-width="1"><line x1="68" y1="24" x2="172" y2="24"/><line x1="68" y1="16" x2="68" y2="35"/><line x1="172" y1="16" x2="172" y2="35"/><line x1="48" y1="38" x2="48" y2="114"/><line x1="38" y1="38" x2="58" y2="38"/><line x1="38" y1="114" x2="58" y2="114"/><line x1="156" y1="78" x2="172" y2="78"/><line x1="154" y1="95" x2="168" y2="110"/></g><g fill="#222" font-size="12"><text x="116" y="19">w</text><text x="35" y="80">h</text><text x="176" y="82">d</text><text x="142" y="96">r</text></g></svg>`;
    }

    if (cat === 'branch') {
      if (sub === 'circle') {
        return `<svg viewBox="0 0 240 146" fill="none"><circle cx="120" cy="74" r="46" stroke="#666" stroke-width="1.3"/><line x1="88" y1="42" x2="152" y2="106" stroke="#1c2d7a" stroke-width="1.1"/><text x="117" y="74" fill="#222" font-size="12">D</text></svg>`;
      }
      return `<svg viewBox="0 0 240 146" fill="none"><rect x="68" y="38" width="104" height="76" rx="${sub === 'waist' ? 38 : 14}" stroke="#666" stroke-width="1.3"/><g stroke="#1c2d7a" stroke-width="1"><line x1="68" y1="24" x2="172" y2="24"/><line x1="48" y1="38" x2="48" y2="114"/><line x1="152" y1="96" x2="168" y2="110"/></g><g fill="#222" font-size="12"><text x="116" y="19">w</text><text x="35" y="80">h</text>${sub === 'rect' ? '<text x="139" y="95">r</text>' : ''}</g></svg>`;
    }

    if (cat === 'vgroove') {
      if (sub === 'cutbottom') {
        return `<svg viewBox="0 0 240 146" fill="none" stroke="#666" stroke-width="1.1"><rect x="58" y="18" width="118" height="44"/><polygon points="72,10 162,10 124,46 124,58 110,58 110,46" stroke="#444"/><rect x="58" y="82" width="118" height="48"/><rect x="111" y="96" width="12" height="10"/><rect x="108" y="116" width="18" height="14"/><g fill="#1c2d7a" stroke="none" font-size="10"><text x="103" y="28">A</text><text x="124" y="28">B</text><text x="38" y="62">Z</text><text x="86" y="74">Y</text><text x="113" y="142">W</text></g></svg>`;
      }
      return `<svg viewBox="0 0 240 146" fill="none"><rect x="60" y="36" width="120" height="62" stroke="#777" stroke-width="1.2"/><line x1="60" y1="42" x2="180" y2="42" stroke="#999" stroke-dasharray="3 2"/><line x1="60" y1="92" x2="180" y2="92" stroke="#999" stroke-dasharray="3 2"/><path d="M72,26 H168 L126,76 Q120,83 114,76 Z" stroke="#555" stroke-width="1.2"/><line x1="120" y1="14" x2="120" y2="128" stroke="#777" stroke-dasharray="4 2"/><g stroke="#1c2d7a" stroke-width="1"><line x1="60" y1="118" x2="120" y2="118"/><line x1="48" y1="84" x2="48" y2="98"/></g><g fill="#222" font-size="11"><text x="116" y="54">A</text>${sub === 'round' ? '<text x="142" y="75">R</text>' : ''}<text x="36" y="95">Z</text><text x="88" y="130">Y</text></g></svg>`;
    }

    if (cat === 'arc') {
      return `<svg viewBox="0 0 240 146" fill="none"><rect x="66" y="36" width="116" height="68" stroke="#777" stroke-width="1.2"/><path d="M54,28 H98 V50 A22,22 0 0 0 98,94 V112 H54 Z" stroke="#444" stroke-width="1.2"/><line x1="46" y1="70" x2="190" y2="70" stroke="#777" stroke-dasharray="4 2"/><g fill="#1c2d7a" font-size="11"><text x="86" y="76">r</text><text x="114" y="68">x</text><text x="74" y="132">L</text></g></svg>`;
    }

    return '';
  }

  function renderParaContent() {
    if (!st.activeTool) {
      return `<div class="ad-para-wrap"></div>`;
    }
    const { cat, sub } = st.activeTool;

    if (cat === 'main') {
      const prof = MAIN_PROFILES.find((p) => p.key === sub) || MAIN_PROFILES[1];
      const opts = MAIN_PROFILES.map((p) => `<option value="${p.key}" ${p.key === prof.key ? 'selected' : ''}>${p.typeLabel}</option>`).join('');
      const rows = prof.rows.map(([lbl, val]) => `<div class="ad-pg-row"><span class="ad-pg-lbl">${lbl}</span><span class="ad-pg-val"><input type="text" value="${val}" aria-label="${lbl}"></span></div>`).join('');
      return `<div class="ad-para-wrap">
        <div class="ad-propgrid">
          <div class="ad-pg-type"><span>Type</span><select id="ad-para-type" aria-label="Main tube type">${opts}</select></div>
          <div class="ad-pg-cat"><span>Section</span><i>∧</i></div>
          ${rows}
          <div class="ad-pg-cat"><span>Extrusion base</span><i>∧</i></div>
          <div class="ad-pg-row"><span class="ad-pg-lbl">Length</span><span class="ad-pg-val"><input type="text" value="${prof.len}" aria-label="Length"></span></div>
        </div>
        <div class="ad-para-footer"><button type="button" class="ad-apply-btn" id="ad-para-apply">Apply</button></div>
      </div>`;
    }

    if (cat === 'branch') {
      const bOpts = [['circle', 'Circle'], ['rect', 'Rectangle'], ['waist', 'Oblate'], ['ellipse', 'Ellipse']]
        .map(([k, l]) => `<option value="${k}" ${k === sub ? 'selected' : ''}>${l}</option>`).join('');
      const arrayRows = st.activeTool.arrayOn
        ? `<div class="ad-pg-row focused"><span class="ad-pg-lbl">Enable</span><span class="ad-pg-val check-cell"><input type="checkbox" id="ad-branch-array-chk" checked aria-label="Enable array"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Arrange by ...</span><span class="ad-pg-val check-cell"><input type="checkbox" aria-label="Arrange by X/Y branch"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Offset(X)</span><span class="ad-pg-val"><input type="text" value="30 mm" aria-label="Offset X"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Array count(X)</span><span class="ad-pg-val"><input type="text" value="1" aria-label="Array count X"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Offset(Y)</span><span class="ad-pg-val"><input type="text" value="30 mm" aria-label="Offset Y"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Array count(Y)</span><span class="ad-pg-val"><input type="text" value="2" aria-label="Array count Y"></span></div>`
        : `<div class="ad-pg-row"><span class="ad-pg-lbl">Enable</span><span class="ad-pg-val check-cell"><input type="checkbox" id="ad-branch-array-chk" aria-label="Enable array"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Arrange by ...</span><span class="ad-pg-val check-cell"><input type="checkbox" aria-label="Arrange by X/Y branch"></span></div>`;

      const secRows = sub === 'circle'
        ? `<div class="ad-pg-row"><span class="ad-pg-lbl">Dia</span><span class="ad-pg-val"><input type="text" value="10 mm" aria-label="Dia"></span></div>`
        : `<div class="ad-pg-row"><span class="ad-pg-lbl">Radius(r)</span><span class="ad-pg-val"><input type="text" value="2 mm" aria-label="Radius"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Width(w)</span><span class="ad-pg-val"><input type="text" value="20 mm" aria-label="Width"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Height(h)</span><span class="ad-pg-val"><input type="text" value="20 mm" aria-label="Height"></span></div>`;

      const topBlock = st.activeTool.scrolled
        ? `<div class="ad-pg-row"><span class="ad-pg-lbl">Z rotate</span><span class="ad-pg-val"><input type="text" value="0 °" aria-label="Z rotate"></span></div>
           <div class="ad-pg-cat"><span>Array</span><i>∧</i></div>
           ${arrayRows}
           <div class="ad-pg-cat"><span>Section</span><i>∧</i></div>
           ${secRows}`
        : `<div class="ad-pg-type"><span>Type</span><select id="ad-para-type" aria-label="Branch type">${bOpts}</select></div>
           <div class="ad-pg-cat"><span>Extrusion cut</span><i>∧</i></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Mark</span><span class="ad-pg-val check-cell"><input type="checkbox" aria-label="Mark"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Through com...</span><span class="ad-pg-val check-cell"><input type="checkbox" aria-label="Through completely"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Extrusion len...</span><span class="ad-pg-val"><input type="text" value="50 mm" aria-label="Extrusion length"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Reverse ext...</span><span class="ad-pg-val check-cell"><input type="checkbox" aria-label="Reverse extrusion"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Reverse cut</span><span class="ad-pg-val check-cell"><input type="checkbox" aria-label="Reverse cut"></span></div>
           <div class="ad-pg-cat"><span>Translation position</span><i>∧</i></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Translation p...</span><span class="ad-pg-val"><input type="text" value="0 mm" aria-label="Translation X"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Translation p...</span><span class="ad-pg-val"><input type="text" value="50 mm" aria-label="Translation Y"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Translation p...</span><span class="ad-pg-val"><input type="text" value="0 mm" aria-label="Translation Z"></span></div>
           <div class="ad-pg-cat"><span>Rotate</span><i>∧</i></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">X rotate</span><span class="ad-pg-val"><input type="text" value="0 °" aria-label="X rotate"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Y rotate</span><span class="ad-pg-val"><input type="text" value="0 °" aria-label="Y rotate"></span></div>
           <div class="ad-pg-row"><span class="ad-pg-lbl">Z rotate</span><span class="ad-pg-val"><input type="text" value="0 °" aria-label="Z rotate"></span></div>
           <div class="ad-pg-cat"><span>Array</span><i>∧</i></div>
           ${arrayRows}
           <div class="ad-pg-cat"><span>Section</span><i>∧</i></div>
           ${secRows}`;

      return `<div class="ad-para-wrap">
        <div class="ad-propgrid" id="ad-branch-grid">${topBlock}</div>
        <div class="ad-para-footer"><button type="button" class="ad-apply-btn" id="ad-para-apply">Apply</button></div>
      </div>`;
    }

    if (cat === 'vgroove') {
      const vg = VGROOVE_TYPES.find((v) => v.key === sub) || VGROOVE_TYPES[0];
      const opts = VGROOVE_TYPES.map((v) => `<option value="${v.key}" ${v.key === vg.key ? 'selected' : ''}>${v.menu}</option>`).join('');
      const renderRows = (arr) => arr.map(([lbl, val]) => typeof val === 'boolean'
        ? `<div class="ad-pg-row"><span class="ad-pg-lbl">${lbl}</span><span class="ad-pg-val check-cell"><input type="checkbox" ${val ? 'checked' : ''} aria-label="${lbl}"></span></div>`
        : `<div class="ad-pg-row"><span class="ad-pg-lbl">${lbl}</span><span class="ad-pg-val"><input type="text" value="${val}" aria-label="${lbl}"></span></div>`).join('');

      return `<div class="ad-para-wrap">
        <div class="ad-propgrid">
          <div class="ad-pg-type"><span>Type</span><select id="ad-para-type" aria-label="V-groove type">${opts}</select></div>
          <div class="ad-pg-cat"><span>Shape para</span><i>∧</i></div>
          ${renderRows(vg.rows)}
          <div class="ad-pg-cat"><span>Position para</span><i>∧</i></div>
          ${renderRows(vg.pos)}
          <div class="ad-pg-cat"><span>Array</span><i>∧</i></div>
          <div class="ad-pg-row"><span class="ad-pg-lbl">Enable</span><span class="ad-pg-val check-cell"><input type="checkbox" aria-label="Enable V-groove array"></span></div>
          <div class="ad-pg-row"><span class="ad-pg-lbl">Offset(Y)</span><span class="ad-pg-val"><input type="text" value="30 mm" aria-label="Offset Y"></span></div>
          <div class="ad-pg-row"><span class="ad-pg-lbl">Array count(Y)</span><span class="ad-pg-val"><input type="text" value="1" aria-label="Array count Y"></span></div>
        </div>
        <div class="ad-para-footer"><button type="button" class="ad-apply-btn" id="ad-para-apply">Apply</button></div>
      </div>`;
    }

    if (cat === 'arc') {
      return `<div class="ad-para-wrap">
        <div class="ad-propgrid">
          <div class="ad-pg-type"><span>Type</span><select id="ad-para-type" aria-label="Cut type"><option value="arc" selected>Arc tube top</option><option value="cut">Cut</option></select></div>
          <div class="ad-pg-cat"><span>Tube top</span><i>∧</i></div>
          <div class="ad-pg-row"><span class="ad-pg-lbl">Center position...</span><span class="ad-pg-val"><input type="text" value="5 mm" aria-label="Center position x"></span></div>
          <div class="ad-pg-row"><span class="ad-pg-lbl">Interval betwee...</span><span class="ad-pg-val"><input type="text" value="30 mm" aria-label="Interval L"></span></div>
          <div class="ad-pg-row"><span class="ad-pg-lbl">Radius(r)</span><span class="ad-pg-val"><input type="text" value="20 mm" aria-label="Radius r"></span></div>
          <div class="ad-pg-row"><span class="ad-pg-lbl">Tube top Y rotate</span><span class="ad-pg-val"><input type="text" value="0 °" aria-label="Tube top Y rotate"></span></div>
          <div class="ad-pg-row"><span class="ad-pg-lbl">Reverse</span><span class="ad-pg-val check-cell"><input type="checkbox" aria-label="Reverse"></span></div>
        </div>
        <div class="ad-para-footer"><button type="button" class="ad-apply-btn" id="ad-para-apply">Apply</button></div>
      </div>`;
    }

    // cat === 'cut'
    return `<div class="ad-para-wrap">
      <div class="ad-propgrid">
        <div class="ad-pg-type"><span>Type</span><select id="ad-para-type" aria-label="Cut type"><option value="arc">Arc tube top</option><option value="cut" selected>Cut</option></select></div>
        <div class="ad-pg-cat"><span>Translate</span><i>∧</i></div>
        <div class="ad-pg-row"><span class="ad-pg-lbl">X</span><span class="ad-pg-val"><input type="text" value="0 mm" aria-label="Translate X"></span></div>
        <div class="ad-pg-row"><span class="ad-pg-lbl">Y</span><span class="ad-pg-val"><input type="text" value="0 mm" aria-label="Translate Y"></span></div>
        <div class="ad-pg-row"><span class="ad-pg-lbl">Z</span><span class="ad-pg-val"><input type="text" value="0 mm" aria-label="Translate Z"></span></div>
        <div class="ad-pg-cat"><span>Rotate</span><i>∧</i></div>
        <div class="ad-pg-row"><span class="ad-pg-lbl">X rotate</span><span class="ad-pg-val"><input type="text" value="0 °" aria-label="X rotate"></span></div>
        <div class="ad-pg-row"><span class="ad-pg-lbl">Y rotate</span><span class="ad-pg-val"><input type="text" value="0 °" aria-label="Y rotate"></span></div>
        <div class="ad-pg-row"><span class="ad-pg-lbl">Z rotate</span><span class="ad-pg-val"><input type="text" value="0 °" aria-label="Z rotate"></span></div>
        <div class="ad-pg-row"><span class="ad-pg-lbl">Left cutting surface</span><span class="ad-pg-val check-cell"><input type="checkbox" aria-label="Left cutting surface"></span></div>
      </div>
      <div class="ad-para-footer"><button type="button" class="ad-apply-btn" id="ad-para-apply">Apply</button></div>
    </div>`;
  }

  function render3DCadScene() {
    const showSolid = st.baseCommitted || (st.activeTool && st.activeTool.cat === 'main');
    const profKey = st.activeTool?.cat === 'main' ? st.activeTool.sub : st.baseKey;
    const hasTopHole = st.features.some((f) => f.kind === 'branch' && !f.hidden);
    const hasSlopedEnd = st.features.some((f) => f.kind === 'vgroove' && !f.hidden);

    let solidSvg = '';
    if (showSolid) {
      if (profKey === 'c') {
        solidSvg = `<g stroke="#2a2344" stroke-width="1.2" stroke-linejoin="round">
          <polygon points="242,410 552,250 620,290 310,450" fill="#5b4a9e"/>
          <polygon points="310,450 620,290 620,313 310,473" fill="#6d5bb5"/>
          <polygon points="220,250 530,90 820,260 510,420" fill="#7d6bc4"/>
          <polygon points="510,420 820,260 820,425 510,590" fill="#6a58b0"/>
          <polygon points="220,250 510,420 510,590 420,538 420,515 488,554 488,434 242,290 242,410 310,450 310,473 220,420" fill="#8f7dd6"/>
        </g>`;
      } else if (profKey === 'circle') {
        solidSvg = `<defs><linearGradient id="ad-cyl" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#a594ea"/><stop offset="0.55" stop-color="#7563be"/><stop offset="1" stop-color="#514193"/></linearGradient></defs>
          <path d="M290,340 L630,150 C690,130 760,210 735,305 L395,495 Z" fill="url(#ad-cyl)" stroke="#2b2345" stroke-width="1.2"/>
          <ellipse cx="342" cy="418" rx="76" ry="96" transform="rotate(-24 342 418)" fill="#8574cc" stroke="#2b2345" stroke-width="1.3"/>
          <ellipse cx="342" cy="418" rx="64" ry="82" transform="rotate(-24 342 418)" fill="#59499b" stroke="#2b2345" stroke-width="1.1"/>`;
      } else {
        // Shaded 3D Rectangular Tube (with optional committed hole & sloped V-end)
        const frontTopLeft = hasSlopedEnd ? '375,265' : '275,305';
        const frontTopRight = hasSlopedEnd ? '555,370' : '455,410';
        solidSvg = `<g stroke="#2a2244" stroke-width="1.2" stroke-linejoin="round">
          <polygon points="${frontTopLeft} 635,115 815,220 ${frontTopRight}" fill="#8371cb"/>
          <polygon points="${frontTopRight} 815,220 815,385 455,585" fill="#6d5bb5"/>
          <polygon points="${frontTopLeft} ${frontTopRight} 455,585 275,480" fill="#7a68c2"/>
          <polygon points="${hasSlopedEnd ? '382,285 540,378' : '292,326 438,412'} 438,560 292,474" fill="#58479c"/>
          ${hasTopHole ? '<ellipse cx="556" cy="252" rx="25" ry="15" fill="#4f3e90" stroke="#261e40" stroke-width="1.3"/>' : ''}
        </g>`;
      }
    }

    // Bounded Translucent Green Active Cutter Preview (matching TubeKit 100%)
    let cutterSvg = '';
    if (st.activeTool) {
      const { cat } = st.activeTool;
      if (cat === 'branch') {
        const prism = (dx, dy) => `<g transform="translate(${dx},${dy})" stroke="#2a5d34" stroke-width="1.1">
          <polygon points="315,270 365,242 415,270 365,298" fill="rgba(116, 198, 134, 0.72)"/>
          <polygon points="315,270 365,298 365,495 315,467" fill="rgba(110, 190, 128, 0.58)"/>
          <polygon points="365,298 415,270 415,467 365,495" fill="rgba(90, 170, 108, 0.58)"/>
        </g>`;
        cutterSvg = prism(0, 0) + (st.activeTool.arrayOn ? prism(96, -56) : '');
      } else if (cat === 'vgroove') {
        cutterSvg = `<g stroke="#356e3f" stroke-width="1.1">
          <polygon points="155,345 455,175 685,310 495,535" fill="rgba(104, 184, 115, 0.52)"/>
          <polygon points="455,175 685,310 495,535 385,468" fill="rgba(122, 202, 134, 0.45)"/>
        </g>`;
      } else if (cat === 'arc') {
        cutterSvg = `<g stroke="#346b3d" stroke-width="1.1">
          <polygon points="245,155 320,115 415,170 480,135 585,195 510,238 415,185 345,222" fill="rgba(110, 190, 120, 0.55)"/>
          <polygon points="245,155 345,222 345,560 245,492" fill="rgba(92, 168, 104, 0.52)"/>
          <polygon points="345,222 585,195 585,545 345,560" fill="rgba(116, 196, 128, 0.46)"/>
        </g>`;
      } else if (cat === 'cut') {
        cutterSvg = `<polygon points="295,125 565,275 565,615 295,465" fill="rgba(106, 184, 116, 0.56)" stroke="#3e7d48" stroke-width="1.2"/>`;
      }
    }

    return `<svg class="ad-cad-scene" viewBox="0 0 1100 640">
      ${solidSvg}
      ${cutterSvg}
      <!-- Origin Coordinate Triad -->
      <g transform="translate(465,425)" stroke-width="2">
        <line x1="0" y1="0" x2="0" y2="-78" stroke="#1848ff"/>
        <line x1="0" y1="0" x2="62" y2="-36" stroke="#18e618"/>
        <line x1="0" y1="0" x2="58" y2="34" stroke="#ff1e1e"/>
        <circle cx="0" cy="0" r="2.6" fill="#d4ff00"/>
        <text x="-4" y="-84" fill="#2962ff" font-size="13" stroke="none">Z</text>
        <text x="66" y="-36" fill="#18e618" font-size="13" stroke="none">Y</text>
        <text x="63" y="40" fill="#ff2929" font-size="13" stroke="none">X</text>
      </g>
      <!-- Corner Mini Triad -->
      <g transform="translate(42,598)" stroke-width="1.6">
        <line x1="0" y1="0" x2="0" y2="-30" stroke="#1848ff"/>
        <line x1="0" y1="0" x2="24" y2="-14" stroke="#18e618"/>
        <line x1="0" y1="0" x2="22" y2="13" stroke="#ff1e1e"/>
        <text x="-3" y="-34" fill="#2962ff" font-size="10" stroke="none">Z</text>
        <text x="26" y="-14" fill="#18e618" font-size="10" stroke="none">Y</text>
        <text x="25" y="16" fill="#ff2929" font-size="10" stroke="none">X</text>
      </g>
    </svg>`;
  }

  function renderDrawPopup() {
    if (!st.drawPopup) return '';
    if (st.drawPopup === 'main') {
      return `<div class="ad-draw-popup" id="ad-draw-popup" style="left:6px;top:102px;width:186px">
        ${MAIN_PROFILES.map((p) => `<button type="button" data-main-pick="${p.key}">${ICONS.profIcon(p.icon)}<span>${p.menu}</span></button>`).join('')}
      </div>`;
    }
    if (st.drawPopup === 'branch') {
      const items = [
        ['circle', 'Circle'],
        ['rect', 'Rectangle'],
        ['waist', 'Waist shape'],
        ['ellipse', 'Ellipse'],
        ['nested', 'Nested hole']
      ];
      return `<div class="ad-draw-popup" id="ad-draw-popup" style="left:58px;top:102px;width:146px">
        ${items.map(([k, l]) => `<button type="button" data-branch-pick="${k}">${ICONS.profIcon('tube')}<span>${l}</span></button>`).join('')}
      </div>`;
    }
    if (st.drawPopup === 'vgroove') {
      return `<div class="ad-draw-popup" id="ad-draw-popup" style="left:112px;top:102px;width:176px">
        ${VGROOVE_TYPES.map((v) => `<button type="button" data-vg-pick="${v.key}">${ICONS.vgIcon(v.icon)}<span>${v.menu}</span></button>`).join('')}
      </div>`;
    }
    if (st.drawPopup === 'cut') {
      return `<div class="ad-draw-popup" id="ad-draw-popup" style="left:176px;top:102px;width:138px">
        <button type="button" data-cut-pick="arc">${ICONS.profIcon('tube')}<span>Arc tube top</span></button>
        <button type="button" data-cut-pick="cut">${ICONS.vgIcon('sharp')}<span>Cut</span></button>
      </div>`;
    }
    if (st.drawPopup === 'view') {
      const views = [
        ['front', 'Front view'],
        ['rear', 'Rear view'],
        ['bottom', 'Bottom view'],
        ['top', 'Top view'],
        ['left', 'Left view'],
        ['right', 'Right view'],
        ['full', 'Full view'],
        ['fit', 'Adapt to the window']
      ];
      return `<div class="ad-draw-popup" id="ad-draw-popup" style="left:314px;top:102px;width:162px">
        ${views.map(([k, l]) => `<button type="button" data-view-pick="${k}">${k === 'fit' ? '<span style="width:18px;display:inline-block"></span>' : ICONS.cubeIcon(k)}<span>${l}</span></button>`).join('')}
      </div>`;
    }
    if (st.drawPopup === 'tree') {
      return `<div class="ad-draw-popup" id="ad-draw-popup" style="left:134px;top:222px;width:138px">
        <button type="button" data-tree-act="copy"><span>Copy feature</span></button>
        <button type="button" data-tree-act="delete"><span>Delete feature</span></button>
        <button type="button" data-tree-act="hide"><span>Hidden feature</span></button>
      </div>`;
    }
    return '';
  }

  function renderNestedModal() {
    if (!st.nestedModalOpen) return '';
    const holes = [
      ['circle', 'Circular hole', `<circle cx="15" cy="15" r="10" fill="none" stroke="#1848ff" stroke-width="1.6"/>`],
      ['square', 'Square hole', `<rect x="5" y="5" width="20" height="20" rx="2" fill="none" stroke="#1848ff" stroke-width="1.6"/>`],
      ['ellipse', 'Elliptical hole', `<ellipse cx="15" cy="15" rx="11" ry="7" fill="none" stroke="#1848ff" stroke-width="1.6"/>`],
      ['stadium', 'Stadium shape', `<rect x="4" y="8" width="22" height="14" rx="7" fill="none" stroke="#1848ff" stroke-width="1.6"/>`]
    ];
    return `<section id="ad-nested-modal" role="dialog" aria-modal="true" aria-label="Create nested holes">
      <header class="ad-draw-titlebar">
        <div class="ad-qat"><span style="font-weight:700">⊞</span></div>
        <div class="ad-draw-title">Create nested holes</div>
        <div class="ad-draw-winctrls">
          <button type="button" class="ad-draw-winbtn">—</button>
          <button type="button" class="ad-draw-winbtn">□</button>
          <button type="button" class="ad-draw-winbtn close" id="ad-nested-close" aria-label="Close Create nested holes">×</button>
        </div>
      </header>
      <div class="ad-draw-ribbon">
        <div class="ad-rgroup"><button type="button" class="ad-rbtn"><svg viewBox="0 0 30 30"><rect x="6" y="4" width="18" height="22" rx="2" fill="#fff" stroke="#1c7ed6" stroke-width="1.6"/><path d="M15,10 V20 M10,15 H20" stroke="#1c7ed6" stroke-width="1.8"/></svg><span>New</span></button><span class="ad-rgroup-label">New</span></div>
        <div class="ad-rgroup">
          ${holes.map(([k, lbl, svg]) => `<button type="button" class="ad-rbtn ${st.nestedHoleKind === k ? 'open' : ''}" data-nested-hole="${k}"><svg viewBox="0 0 30 30">${svg}</svg><span>${lbl.replace(' ', '<br>')}</span></button>`).join('')}
          <span class="ad-rgroup-label">Draw hole</span>
        </div>
        <div class="ad-rgroup"><button type="button" class="ad-rbtn wide"><svg viewBox="0 0 30 30" fill="none" stroke="#1c7ed6" stroke-width="1.6"><path d="M6,11 V6 H11 M24,11 V6 H19 M6,19 V24 H11 M24,19 V24 H19"/></svg><span>Adapt to<br>the window</span></button><span class="ad-rgroup-label">View</span></div>
        <div class="ad-rgroup"><button type="button" class="ad-rbtn" id="ad-nested-confirm"><svg viewBox="0 0 30 30" fill="none" stroke="#1c7ed6" stroke-width="2.2"><polyline points="6,16 12,22 24,8"/></svg><span>Confirm</span></button><span class="ad-rgroup-label">Create</span></div>
      </div>
      <div class="ad-nested-body">
        <div class="ad-nested-left">
          <div class="ad-dock-card"><div class="ad-dock-hdr">List</div><div class="ad-nested-list"><div class="ad-nested-item">${holes.find((h) => h[0] === st.nestedHoleKind)[1]}</div></div></div>
          <div class="ad-dock-card"><div class="ad-dock-hdr">Para</div><div class="ad-para-wrap"><div class="ad-propgrid"><div class="ad-pg-cat"><span>Size</span><i></i></div><div class="ad-pg-row"><span class="ad-pg-lbl">Dia</span><span class="ad-pg-val"><input type="text" value="100 mm" aria-label="Nested hole Dia"></span></div></div></div></div>
        </div>
        <div class="ad-nested-canvas">
          <svg viewBox="0 0 690 575">
            <!-- Top & Left Millimeter Rulers -->
            <g stroke="#d0d0d0" stroke-width="0.8" fill="#eee" font-size="11">
              <line x1="28" y1="22" x2="690" y2="22"/><line x1="28" y1="22" x2="28" y2="575"/>
              ${[-60, -50, -40, -30, -20, -10, 0, 10, 20, 30, 40, 50, 60].map((v, i) => {
                const x = 68 + i * 48;
                return `<line x1="${x}" y1="22" x2="${x}" y2="575" stroke="#222"/><line x1="${x}" y1="12" x2="${x}" y2="22"/><text x="${x + 2}" y="13" stroke="none">${v}</text>`;
              }).join('')}
              ${[50, 40, 30, 20, 10, 0, -10, -20, -30, -40, -50].map((v, i) => {
                const y = 36 + i * 50;
                return `<line x1="28" y1="${y}" x2="690" y2="${y}" stroke="#222"/><line x1="18" y1="${y}" x2="28" y2="${y}"/><text x="2" y="${y + 4}" stroke="none">${v}</text>`;
              }).join('')}
            </g>
            <circle cx="356" cy="286" r="245" fill="none" stroke="#15e6e6" stroke-width="1.5"/>
            <g transform="translate(82,535)" stroke="#ddd" stroke-width="1.1" fill="#eee" font-size="12">
              <line x1="0" y1="0" x2="0" y2="-45"/><line x1="0" y1="0" x2="45" y2="0"/>
              <rect x="-4" y="-4" width="8" height="8" fill="none"/>
              <text x="-18" y="-38" stroke="none">Y</text><text x="42" y="16" stroke="none">X</text>
            </g>
          </svg>
        </div>
      </div>
    </section>`;
  }

  function renderWizard() {
    $('ad-wizard-backdrop')?.remove();
    if (!st.wizard) return;

    const { mode, page, dxfLoaded } = st.wizard;
    const isStd = mode === 'std';
    const heading = isStd ? 'Standard part' : 'Wrap';
    const sub = isStd ? 'Add standard parts, standard cutting' : 'Select wrapping para and graphic';

    let bodyHtml = '';
    if (page === 0) {
      const shapes = [
        ['circle', 'Circle', `<circle cx="42" cy="34" r="28" fill="none" stroke="#f0541e" stroke-width="2"/>`],
        ['square', 'Square', `<rect x="14" y="6" width="56" height="56" rx="5" fill="none" stroke="#168a1e" stroke-width="2"/>`],
        ['rect', 'Rectangle', `<rect x="4" y="9" width="76" height="50" rx="5" fill="none" stroke="#0d2df2" stroke-width="2"/>`],
        ['ellipse', 'Ellipse', `<ellipse cx="42" cy="34" rx="38" ry="26" fill="none" stroke="#781082" stroke-width="2"/>`],
        ['stadium', 'Stadium shape', `<rect x="4" y="9" width="76" height="50" rx="25" fill="none" stroke="#ee1111" stroke-width="2"/>`]
      ];
      bodyHtml = `<div class="ad-wiz-shapes-row">${shapes.map(([k, l, svg]) => `<button type="button" class="ad-shape-tile" data-wiz-shape="${k}"><svg viewBox="0 0 84 68">${svg}</svg><span>${l}</span></button>`).join('')}</div>`;
    } else if (page === 1) {
      bodyHtml = `<div class="ad-sec-grid">
        <div class="ad-sec-sketch"><svg width="124" height="92" viewBox="0 0 124 92"><rect x="10" y="12" width="104" height="68" rx="9" fill="none" stroke="#0d2df2" stroke-width="2.4"/></svg></div>
        <div class="ad-sec-fields">
          <div class="ad-field-row"><span>Long side (including chamfe</span><div class="ad-combo-num"><input value="90 mm" aria-label="Long side"><span class="ad-drop-arrow">▾</span></div></div>
          <div class="ad-field-row"><span>Short side (including chamfe</span><div class="ad-combo-num"><input value="50 mm" aria-label="Short side"><span class="ad-drop-arrow">▾</span></div></div>
          <div class="ad-field-row"><span>Chamfer r:</span><div class="ad-combo-num"><input value="5 mm" aria-label="Chamfer r"><span class="ad-drop-arrow">▾</span></div></div>
        </div>
      </div>`;
    } else if (isStd && page === 2) {
      bodyHtml = `<div class="ad-std-p2">
        <div class="ad-std-3dsketch">
          <svg width="160" height="168" viewBox="0 0 160 168" fill="none">
            <path d="M18,92 L92,42 L144,68 L72,118 Z" stroke="#2c3566" stroke-width="1.2"/>
            <path d="M92,42 L144,68 V116 L92,88 Z" stroke="#e61919" stroke-width="1.8"/>
            <rect x="18" y="92" width="74" height="48" rx="6" stroke="#e61919" stroke-width="1.8"/>
            <line x1="92" y1="140" x2="144" y2="116" stroke="#2c3566" stroke-width="1.2"/>
          </svg>
        </div>
        <div class="ad-std-right">
          <div class="ad-std-toprows">
            <div class="ad-std-toprow"><svg width="44" height="24" viewBox="0 0 44 24" fill="none" stroke="#1028eb"><path d="M4,4 H36 M4,4 V20 L12,23 V8 M36,4 V20"/></svg><span>Tube length:</span><div class="ad-combo-num"><input value="200 mm" aria-label="Tube length"><span class="ad-drop-arrow">▾</span></div></div>
            <div class="ad-std-toprow"><svg width="44" height="24" viewBox="0 0 44 24" fill="none" stroke="#1028eb"><path d="M4,22 V4 H40 M8,22 V8 H40"/></svg><span>Tube thickness</span><div class="ad-combo-num"><input value="2 mm" aria-label="Tube thickness"><span class="ad-drop-arrow">▾</span></div></div>
          </div>
          <div class="ad-std-ends">
            <fieldset class="ad-end-gb"><legend>Left end surface</legend>
              <label class="ad-end-radio"><span><input type="radio" name="ad-lend"> X</span><div class="ad-combo-num" style="opacity:.55"><input value="0 °" disabled><span class="ad-drop-arrow">▾</span></div></label>
              <label class="ad-end-radio"><span><input type="radio" name="ad-lend" checked> Z</span><div class="ad-combo-num"><input value="45 °" aria-label="Left Z angle"><span class="ad-drop-arrow">▾</span></div></label>
            </fieldset>
            <fieldset class="ad-end-gb"><legend>Right end surface</legend>
              <label class="ad-end-radio"><span><input type="radio" name="ad-rend"> X</span><div class="ad-combo-num" style="opacity:.55"><input value="0 °" disabled><span class="ad-drop-arrow">▾</span></div></label>
              <label class="ad-end-radio"><span><input type="radio" name="ad-rend" checked> Z</span><div class="ad-combo-num"><input value="0 °" aria-label="Right Z angle"><span class="ad-drop-arrow">▾</span></div></label>
            </fieldset>
          </div>
        </div>
      </div>`;
    } else {
      // Wrap Page 2
      bodyHtml = `<div class="ad-wrap-p2">
        <div class="ad-dxf-bar">
          <button type="button" id="ad-wrap-pick-dxf">Select dxf file</button>
          <input type="text" readonly value="${dxfLoaded ? 'C:\\Users\\admin\\Documents\\fixtures\\ap05-triangle.dxf' : ''}" aria-label="Selected DXF path">
        </div>
        <div class="ad-dxf-meta">
          <span>Dxf size: 10 x 10</span>
          <span style="display:inline-flex;align-items:center;gap:10px">Rotate angle <span class="ad-combo-num" style="width:96px"><input value="0" aria-label="Rotate angle"><span class="ad-drop-arrow">▾</span></span></span>
        </div>
        <div class="ad-wrap-cols">
          <fieldset class="ad-groupbox"><legend>Wrap para</legend>
            <div class="ad-gb-row"><span>Wrap starting:</span><div class="ad-combo-num"><input value="0 mm" aria-label="Wrap starting"><span class="ad-drop-arrow">▾</span></div></div>
            <div class="ad-gb-row"><span>Left section dista</span><div class="ad-combo-num"><input value="10 mm" aria-label="Left section distance"><span class="ad-drop-arrow">▾</span></div></div>
            <div class="ad-gb-row"><span>Right section dist</span><div class="ad-combo-num"><input value="10 mm" aria-label="Right section distance"><span class="ad-drop-arrow">▾</span></div></div>
            <label class="ad-gb-check"><input type="checkbox"> Nested hole recognition</label>
          </fieldset>
          <fieldset class="ad-groupbox"><legend>Part para</legend>
            <div class="ad-gb-row" style="grid-template-columns:64px 82px"><span>Tube thickn</span><div class="ad-combo-num"><input value="2 mm" aria-label="Tube thickness"><span class="ad-drop-arrow">▾</span></div></div>
          </fieldset>
          <div class="ad-wrap-preview-col">
            <div class="ad-wrap-preview-box"><svg width="92" height="66" viewBox="0 0 92 66"><rect x="6" y="8" width="80" height="50" rx="6" fill="none" stroke="#0d2df2" stroke-width="2"/></svg></div>
            <span>Section preview</span>
          </div>
        </div>
      </div>`;
    }

    const wrap = document.createElement('div');
    wrap.id = 'ad-wizard-backdrop';
    wrap.innerHTML = `<section class="ad-wizard ${isStd ? 'ad-std-size' : ''}" role="dialog" aria-modal="true" aria-label="${heading}">
      <header class="ad-wiz-titlebar">
        <span style="color:#e8590c;font-weight:700">⊞</span><span>Standard part</span>
        <div class="ad-wiz-winbtns">${isStd ? '<span>—</span><span>□</span>' : ''}<button type="button" class="ad-wiz-close" id="ad-wiz-close" aria-label="Close wizard">×</button></div>
      </header>
      <div class="ad-wiz-header"><strong>${heading}</strong><span>${sub}</span></div>
      <div class="ad-wiz-body">${bodyHtml}</div>
      <footer class="ad-wiz-footer">
        ${page > 0 ? '<button type="button" class="ad-wiz-btn" id="ad-wiz-back">Back</button>' : ''}
        <span class="ad-wiz-spacer"></span>
        ${page > 0 ? '<button type="button" class="ad-wiz-btn primary" id="ad-wiz-next">Next</button>' : ''}
        <button type="button" class="ad-wiz-btn" id="ad-wiz-cancel">Cancel</button>
      </footer>
    </section>`;
    document.body.append(wrap);

    $('ad-wiz-close').onclick = $('ad-wiz-cancel').onclick = () => { st.wizard = null; renderAll(); };
    if ($('ad-wiz-back')) $('ad-wiz-back').onclick = () => { st.wizard.page = Math.max(0, st.wizard.page - 1); renderAll(); };
    if ($('ad-wiz-next')) $('ad-wiz-next').onclick = () => {
      if (st.wizard.page === 1) { st.wizard.page = 2; renderAll(); }
      else { st.wizard = null; st.emptyLibrary = false; st.drawnCardCommitted = true; window.CVReview?.context('part'); renderAll(); }
    };
    if ($('ad-wrap-pick-dxf')) $('ad-wrap-pick-dxf').onclick = () => { st.wizard.dxfLoaded = true; renderAll(); };
    wrap.querySelectorAll('[data-wiz-shape]').forEach((b) => {
      b.onclick = () => { st.wizard.shape = b.dataset.wizShape; st.wizard.page = 1; renderAll(); };
    });
  }

  function renderDrawWindow() {
    $('ad-draw-window')?.remove();
    if (!st.drawOpen) return;

    const baseProf = MAIN_PROFILES.find((p) => p.key === st.baseKey) || MAIN_PROFILES[1];
    const baseNodeHtml = st.baseCommitted
      ? `<button type="button" class="ad-tree-node child ${st.selectedNode === 'base' ? 'selected' : ''}" data-tree-node="base">Extrusion base--${baseProf.menu}</button>`
      : '';
    const featNodesHtml = st.features.map((f, idx) =>
      `<button type="button" class="ad-tree-node child ${st.selectedNode === idx ? 'selected' : ''} ${f.hidden ? 'hidden-feat' : ''}" data-tree-node="${idx}">${f.name}</button>`
    ).join('');

    const win = document.createElement('section');
    win.id = 'ad-draw-window';
    win.setAttribute('role', 'dialog');
    win.setAttribute('aria-modal', 'true');
    win.setAttribute('aria-label', 'Draw part');
    win.innerHTML = `
      <header class="ad-draw-titlebar">
        <div class="ad-qat">
          <button type="button" class="ad-qat-btn" id="ad-qat-new" title="New">${ICONS.qatNew}</button>
          <button type="button" class="ad-qat-btn" id="ad-qat-open" title="Open .eedf">${ICONS.qatOpen}</button>
          <button type="button" class="ad-qat-btn" id="ad-qat-save" title="Save .eedf">${ICONS.qatSave}</button>
          <button type="button" class="ad-qat-btn" id="ad-qat-undo" title="Undo">${ICONS.qatUndo}</button>
          <button type="button" class="ad-qat-btn" id="ad-qat-redo" title="Redo">${ICONS.qatRedo}</button>
        </div>
        <div class="ad-draw-title">Draw part</div>
        <div class="ad-draw-winctrls">
          <button type="button" class="ad-draw-winbtn" aria-label="Minimize">—</button>
          <button type="button" class="ad-draw-winbtn" aria-label="Restore">□</button>
          <button type="button" class="ad-draw-winbtn close" id="ad-draw-close" aria-label="Close Draw part">×</button>
        </div>
      </header>
      <div class="ad-draw-ribbon">
        <div class="ad-rgroup">
          <button type="button" class="ad-rbtn ${st.drawPopup === 'main' ? 'open' : ''}" id="ad-rb-main" ${st.baseCommitted ? 'disabled' : ''}>
            ${ICONS.ribMain}<span>Main tube</span><span class="ad-rcaret">▾</span>
          </button>
          <button type="button" class="ad-rbtn ${st.drawPopup === 'branch' ? 'open' : ''}" id="ad-rb-branch" ${!st.baseCommitted ? 'disabled' : ''}>
            ${ICONS.ribBranch}<span>Branch</span><span class="ad-rcaret">▾</span>
          </button>
          <button type="button" class="ad-rbtn wide ${st.drawPopup === 'vgroove' ? 'open' : ''}" id="ad-rb-vgroove" ${!st.baseCommitted ? 'disabled' : ''}>
            ${ICONS.ribVGroove}<span>Sharp<br>V-groove <small class="ad-rcaret">▾</small></span>
          </button>
          <button type="button" class="ad-rbtn ${st.drawPopup === 'cut' ? 'open' : ''}" id="ad-rb-cut" ${!st.baseCommitted ? 'disabled' : ''}>
            ${ICONS.ribCut}<span>Cut</span><span class="ad-rcaret">▾</span>
          </button>
          <span class="ad-rgroup-label">Design</span>
        </div>
        <div class="ad-rgroup" style="min-width:94px;justify-content:center">
          <button type="button" class="ad-rbtn" id="ad-rb-confirm" ${!st.baseCommitted ? 'disabled' : ''}>
            ${ICONS.ribConfirm}<span>Confirm</span>
          </button>
          <span class="ad-rgroup-label">Generate part</span>
        </div>
        <div class="ad-rgroup">
          <button type="button" class="ad-rbtn ${st.drawPopup === 'view' ? 'open' : ''}" id="ad-rb-view">
            ${ICONS.ribView}<span>View</span><span class="ad-rcaret">▾</span>
          </button>
          <span class="ad-rgroup-label">Display</span>
        </div>
      </div>
      <div class="ad-draw-body">
        <aside class="ad-left-dock">
          <section class="ad-dock-card">
            <div class="ad-dock-hdr">Resource tree</div>
            <div class="ad-tree-box" id="ad-tree-box">
              <button type="button" class="ad-tree-node ${st.selectedNode === 'root' ? 'selected' : ''}" data-tree-node="root">Part1</button>
              ${baseNodeHtml}
              ${featNodesHtml}
            </div>
          </section>
          <section class="ad-dock-card">
            <div class="ad-dock-hdr">Para</div>
            ${renderParaContent()}
          </section>
          <section class="ad-dock-card">
            <div class="ad-dock-hdr">Preview</div>
            <div class="ad-preview-box">${renderSchematicSvg()}</div>
          </section>
        </aside>
        <div class="ad-cad-viewport" id="ad-cad-viewport">${render3DCadScene()}</div>
      </div>
      ${renderDrawPopup()}
      ${renderNestedModal()}
    `;
    document.body.append(win);

    // Wire Draw Part controls
    $('ad-draw-close').onclick = () => { st.drawOpen = false; st.drawPopup = null; st.nestedModalOpen = false; renderAll(); };
    $('ad-qat-new').onclick = () => { st.baseCommitted = false; st.features = []; st.activeTool = null; st.selectedNode = 'root'; renderAll(); };
    $('ad-rb-main').onclick = (e) => { e.stopPropagation(); st.drawPopup = st.drawPopup === 'main' ? null : 'main'; renderAll(); };
    $('ad-rb-branch').onclick = (e) => { e.stopPropagation(); st.drawPopup = st.drawPopup === 'branch' ? null : 'branch'; renderAll(); };
    $('ad-rb-vgroove').onclick = (e) => { e.stopPropagation(); st.drawPopup = st.drawPopup === 'vgroove' ? null : 'vgroove'; renderAll(); };
    $('ad-rb-cut').onclick = (e) => { e.stopPropagation(); st.drawPopup = st.drawPopup === 'cut' ? null : 'cut'; renderAll(); };
    $('ad-rb-view').onclick = (e) => { e.stopPropagation(); st.drawPopup = st.drawPopup === 'view' ? null : 'view'; renderAll(); };
    $('ad-rb-confirm').onclick = () => {
      st.drawOpen = false;
      st.drawPopup = null;
      st.emptyLibrary = false;
      st.drawnCardCommitted = true;
      window.CVReview?.context('part');
      renderAll();
    };

    // Dropdown item handlers
    win.querySelectorAll('[data-main-pick]').forEach((b) => {
      b.onclick = () => { st.drawPopup = null; st.baseKey = b.dataset.mainPick; st.activeTool = { cat: 'main', sub: st.baseKey }; renderAll(); };
    });
    win.querySelectorAll('[data-branch-pick]').forEach((b) => {
      b.onclick = () => {
        st.drawPopup = null;
        const k = b.dataset.branchPick;
        if (k === 'nested') { st.nestedModalOpen = true; st.activeTool = null; }
        else { st.activeTool = { cat: 'branch', sub: k, arrayOn: false, scrolled: false }; }
        renderAll();
      };
    });
    win.querySelectorAll('[data-vg-pick]').forEach((b) => {
      b.onclick = () => { st.drawPopup = null; st.activeTool = { cat: 'vgroove', sub: b.dataset.vgPick }; renderAll(); };
    });
    win.querySelectorAll('[data-cut-pick]').forEach((b) => {
      b.onclick = () => { st.drawPopup = null; const k = b.dataset.cutPick; st.activeTool = { cat: k, sub: k }; renderAll(); };
    });
    win.querySelectorAll('[data-view-pick]').forEach((b) => {
      b.onclick = () => { st.drawPopup = null; st.camera = b.dataset.viewPick; renderAll(); };
    });

    // Para Type selector & Array toggle & Apply
    const paraType = $('ad-para-type');
    if (paraType) {
      paraType.onchange = () => {
        if (st.activeTool.cat === 'arc' || st.activeTool.cat === 'cut') {
          st.activeTool = { cat: paraType.value, sub: paraType.value };
        } else {
          st.activeTool.sub = paraType.value;
          if (st.activeTool.cat === 'main') st.baseKey = paraType.value;
        }
        renderAll();
      };
    }
    const arrChk = $('ad-branch-array-chk');
    if (arrChk) {
      arrChk.onchange = () => { st.activeTool.arrayOn = arrChk.checked; renderAll(); };
    }
    const applyBtn = $('ad-para-apply');
    if (applyBtn) {
      applyBtn.onclick = () => {
        if (!st.activeTool) return;
        if (st.activeTool.cat === 'main') {
          st.baseCommitted = true;
          st.baseKey = st.activeTool.sub;
        } else if (st.activeTool.cat === 'branch') {
          const nm = st.activeTool.sub === 'circle' ? 'Circle' : st.activeTool.sub === 'rect' ? 'Rectangle' : st.activeTool.sub === 'waist' ? 'Waist shape' : 'Ellipse';
          st.features.push({ name: `Extrusion cut--${nm}`, kind: 'branch', sub: st.activeTool.sub, hidden: false });
        } else if (st.activeTool.cat === 'vgroove') {
          const vg = VGROOVE_TYPES.find((v) => v.key === st.activeTool.sub) || VGROOVE_TYPES[0];
          st.features.push({ name: `Extrusion cut--${vg.menu}`, kind: 'vgroove', sub: vg.key, hidden: false });
        } else if (st.activeTool.cat === 'arc') {
          st.features.push({ name: 'Extrusion cut--Arc tube top', kind: 'arc', sub: 'arc', hidden: false });
        } else if (st.activeTool.cat === 'cut') {
          st.features.push({ name: 'Extrusion cut--Cut', kind: 'cut', sub: 'cut', hidden: false });
        }
        st.activeTool = null;
        st.selectedNode = 'root';
        renderAll();
      };
    }

    // Resource tree click & context menu
    win.querySelectorAll('[data-tree-node]').forEach((b) => {
      b.onclick = () => {
        const v = b.dataset.treeNode;
        st.drawPopup = null;
        if (v === 'root') { st.selectedNode = 'root'; st.activeTool = null; }
        else if (v === 'base') { st.selectedNode = 'base'; st.activeTool = { cat: 'main', sub: st.baseKey }; }
        else {
          const idx = +v;
          st.selectedNode = idx;
          const f = st.features[idx];
          if (f) st.activeTool = { cat: f.kind, sub: f.sub, arrayOn: false, scrolled: false };
        }
        renderAll();
      };
      b.oncontextmenu = (ev) => {
        ev.preventDefault();
        const v = b.dataset.treeNode;
        if (v !== 'root' && v !== 'base') {
          st.selectedNode = +v;
          st.drawPopup = 'tree';
          renderAll();
        }
      };
    });

    win.querySelectorAll('[data-tree-act]').forEach((b) => {
      b.onclick = () => {
        const act = b.dataset.treeAct;
        const idx = typeof st.selectedNode === 'number' ? st.selectedNode : -1;
        if (idx >= 0 && st.features[idx]) {
          if (act === 'copy') st.features.splice(idx + 1, 0, { ...st.features[idx] });
          else if (act === 'delete') st.features.splice(idx, 1);
          else if (act === 'hide') st.features[idx].hidden = !st.features[idx].hidden;
        }
        st.drawPopup = null;
        st.selectedNode = 'root';
        renderAll();
      };
    });

    // Nested holes modal controls
    if ($('ad-nested-close')) $('ad-nested-close').onclick = () => { st.nestedModalOpen = false; renderAll(); };
    if ($('ad-nested-confirm')) $('ad-nested-confirm').onclick = () => {
      st.nestedModalOpen = false;
      st.features.push({ name: 'Extrusion cut--Nested hole', kind: 'branch', sub: 'circle', hidden: false });
      renderAll();
    };
    win.querySelectorAll('[data-nested-hole]').forEach((b) => {
      b.onclick = () => { st.nestedHoleKind = b.dataset.nestedHole; renderAll(); };
    });
  }

  function renderMainSidebarAndAddPopup() {
    const addBtn = $('tool-add');
    if (addBtn) {
      addBtn.innerHTML = `<span>＋</span><span class="add-caret">▾</span>`;
      addBtn.classList.toggle('menu-open', st.addPopupOpen);
      addBtn.onclick = (ev) => {
        ev.stopPropagation();
        st.addPopupOpen = !st.addPopupOpen;
        renderAll();
      };
    }

    document.body.classList.toggle('ad-empty-library', st.emptyLibrary);

    const partsList = $('parts-list');
    if (partsList) {
      if (st.emptyLibrary) {
        const entries = [
          ['file', 'Add from file', ICONS.addFile],
          ['std', 'Add standard part', ICONS.addStd],
          ['wrap', 'Add wrapping part', ICONS.addWrap],
          ['draw', 'Draw part', ICONS.drawPart],
          ['railing', 'Add railing part', ICONS.railing],
          ['quick', 'Quick create part', ICONS.quickCreate],
          ['stair', 'Dismantling of stair railings', ICONS.stairRailing]
        ];
        partsList.innerHTML = `<div id="ad-empty-panel">
          <div class="ad-empty-heading">No parts added. Please select:</div>
          ${entries.map(([k, lbl, ico]) => `<button type="button" class="ad-entry-btn ${k === 'draw' ? 'ad-focus-ring' : ''}" data-entry-act="${k}"><span class="ad-entry-ico">${ico}</span><span>${lbl}</span></button>`).join('')}
        </div>`;
        partsList.querySelectorAll('[data-entry-act]').forEach((b) => {
          b.onclick = () => handleAddAction(b.dataset.entryAct);
        });
      } else if (st.drawnCardCommitted) {
        partsList.innerHTML = `
          <div class="ad-drawn-group">
            <span>∨</span><input type="checkbox" aria-label="Group select">
            <div><strong>Circle D60 Thickness2</strong><br>Part type: 1, Un-nested: 1, Total count: 1</div>
          </div>
          <div class="ad-drawn-card">
            <input type="checkbox" aria-label="Select Circle D60">
            <svg width="62" height="54" viewBox="0 0 62 54">
              <path d="M12,34 L40,14 C46,12 52,20 49,29 L21,49 Z" fill="#7c6bc4" stroke="#2c2348"/>
              <ellipse cx="16" cy="41" rx="7" ry="9" transform="rotate(-24 16 41)" fill="#8f7ed8" stroke="#2c2348"/>
            </svg>
            <div class="ad-drawn-info">
              <div class="ad-drawn-title">Circle D60</div>
              <div class="ad-drawn-dims">60mm X 60mm X 100mm</div>
              <div class="ad-drawn-actions">
                <span class="ad-drawn-qty"><span>1 / 1</span><span>▾</span></span>
                <button type="button" class="ad-icon-btn" id="ad-reedit-drawn" title="Edit part in Draw part" aria-label="Edit part">
                  <svg width="16" height="16" viewBox="0 0 16 16"><polygon points="11,2 14,5 6,13 3,13 3,10" fill="#4dabf7" stroke="#1864ab"/></svg>
                </button>
                <button type="button" class="ad-icon-btn" title="Copy part" aria-label="Copy part">
                  <svg width="16" height="16" viewBox="0 0 16 16" fill="none" stroke="#1864ab"><rect x="3" y="4" width="7" height="9"/><rect x="6" y="2" width="7" height="9" fill="#fff"/></svg>
                </button>
              </div>
            </div>
          </div>`;
        $('ad-reedit-drawn').onclick = () => {
          st.drawOpen = true;
          st.baseCommitted = true;
          st.baseKey = 'circle';
          st.selectedNode = 'base';
          st.activeTool = { cat: 'main', sub: 'circle' };
          renderAll();
        };
        if ($('viewport-title')) $('viewport-title').textContent = 'Circle D60';
        if ($('viewport-spec')) $('viewport-spec').textContent = 'Circle D60 X Thickness2 X Length100 Unit: mm';
      }
    }
    const ptag = document.querySelector('.preview-tag');
    if (ptag) ptag.textContent = 'ADD-DRAW R01 · INSPIRE TARGET';

    $('ad-add-popup')?.remove();
    if (st.addPopupOpen) {
      const popup = document.createElement('div');
      popup.id = 'ad-add-popup';
      popup.setAttribute('role', 'menu');
      const items = [
        ['file', 'Add from file(U)', ICONS.addFile],
        ['std', 'Add standard part(V)', ICONS.addStd],
        ['wrap', 'Add wrapping part(W)', ICONS.addWrap],
        ['draw', 'Draw part (X)', ICONS.drawPart],
        ['railing', 'Add railing part', ICONS.railing],
        ['quick', 'Quick create part', ICONS.quickCreate],
        ['stair', 'Dismantling of stair railings', ICONS.stairRailing]
      ];
      popup.innerHTML = items.map(([k, l, ico]) => `<button type="button" class="ad-popup-item" role="menuitem" data-popup-act="${k}">${ico}<span>${l}</span></button>`).join('');
      document.body.append(popup);
      popup.querySelectorAll('[data-popup-act]').forEach((b) => {
        b.onclick = () => { st.addPopupOpen = false; handleAddAction(b.dataset.popupAct); };
      });
    }
  }

  function handleAddAction(kind) {
    if (kind === 'draw') {
      st.drawOpen = true;
      st.baseCommitted = false;
      st.features = [];
      st.activeTool = null;
      st.selectedNode = 'root';
      renderAll();
    } else if (kind === 'wrap') {
      st.wizard = { mode: 'wrap', page: 0, shape: 'rect', dxfLoaded: false };
      renderAll();
    } else if (kind === 'std') {
      st.wizard = { mode: 'std', page: 0, shape: 'square', dxfLoaded: false };
      renderAll();
    } else if (kind === 'file') {
      $('import-overlay').hidden = false;
      renderAll();
    } else {
      const msg = $('message');
      if (msg) msg.textContent = `${kind === 'railing' ? 'Add railing part' : kind === 'quick' ? 'Quick create part' : 'Dismantling of stair railings'} — separate authoring module; document preserved`;
      renderAll();
    }
  }

  function renderAll() {
    renderMainSidebarAndAddPopup();
    renderWizard();
    renderDrawWindow();
  }

  window.addEventListener('view-fixture-render', () => {
    renderMainSidebarAndAddPopup();
  });

  document.addEventListener('click', (ev) => {
    if (st.addPopupOpen && !ev.target.closest('#ad-add-popup') && !ev.target.closest('#tool-add')) {
      st.addPopupOpen = false;
      renderAll();
    }
    if (st.drawPopup && !ev.target.closest('#ad-draw-popup') && !ev.target.closest('.ad-rbtn')) {
      st.drawPopup = null;
      renderAll();
    }
  });

  document.addEventListener('keydown', (ev) => {
    if (ev.key === 'Escape') {
      if (st.drawPopup) { st.drawPopup = null; renderAll(); }
      else if (st.nestedModalOpen) { st.nestedModalOpen = false; renderAll(); }
      else if (st.addPopupOpen) { st.addPopupOpen = false; renderAll(); }
    }
  });

  applyPresetState(initialState);
  renderAll();
})();
