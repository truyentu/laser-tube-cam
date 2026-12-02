// One-shot mutable entry publication after the explicit R02 freeze; never rerun to resume.
import fs from 'node:fs';
const directory = 'docs/reviews/settings-layers-v1-r02-approval';
const source = fs.readFileSync('OPEN-REVIEW.html','utf8');
if (!source.includes('SL-R02-P1 · UI / FUNCTIONS NOT_REVIEWED')) throw Error('Entry already published or unexpected revision');
const baseline = JSON.parse(fs.readFileSync('docs/approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json','utf8'));
if (baseline.approval.layout !== 'APPROVED' || baseline.approval.function_map !== 'APPROVED') throw Error('R02 not frozen/approved');
let updated = source.replaceAll('docs/drafts/tubekit/settings-layers-v1/review/SL-R02-P1/','docs/approved/TK-LAYERS-008/SL-R02-P1/');
updated = updated.replaceAll('docs/approved/TK-LAYERS-008/SL-R02-P1/REVIEW.html?variant=','docs/approved-view/TK-LAYERS-008.html?variant=');
const replacements = [
 ['UI INSPIRE · EXACT REVIEW CANDIDATE','UI INSPIRE · SELECTED APPROVED BASELINE'],
 ['SL-R02-P1 · UI / FUNCTIONS NOT_REVIEWED','SL-R02-P1 · UI / FUNCTIONS APPROVED'],
 ['Kiểm shell, rồi duyệt phần Settings/Layers','R02 đã duyệt — chuẩn cho bước sửa Qt'],
 ['2. Review17states','2. Xem17states đã duyệt'],
 ['PASS shell không là native parity hoặc design approval.','Approval ghi ngày 2026-11-11. QA HTML không xác minh Qt/native parity.'],
 ['Phạm vi mới cần review','Phạm vi Settings/Layers đã duyệt'],
 ['Chín selected baselines giữ nguyên','10 selected baselines · 9 baseline cũ giữ nguyên'],
 ['Approval registry chưa thay đổi. Candidate R02 chỉ trở thành chuẩn mới sau scoped review/approval.','Registry đã chọn R02: 17 states / 4 contracts SL-01…SL-04. Bước tiếp theo: trace model/stage/I/O/Qt rồi sửa chính project Qt hiện có; actual capture và đối chiếu mỗi slice.'],
 ['Qt chưa được sửa trong task R02 này.','Qt chưa được sửa trong task R02 này. User đã duyệt R02; không cần duyệt lại scope này.'],
 ['<div class="approved">','<div class="approved"><a href="docs/approved-view/TK-LAYERS-008.html">TK-LAYERS-008 · APPROVED</a>'],
 ['<a href="docs/APPROVALS.md">Registry</a>','<a href="docs/APPROVALS.md">Registry</a> · <a href="docs/approval-decisions/2026-11-11-settings-layers-v1-r02.json">Quyết định duyệt R02</a>']
];
for (const [from,to] of replacements) { if (!updated.includes(from)) throw Error('Entry text not found: '+from); updated = updated.replace(from,to); }
fs.mkdirSync(directory,{recursive:true});
fs.writeFileSync(directory+'/OPEN-REVIEW-before-approval.html',source,{flag:'wx'});
fs.writeFileSync('OPEN-REVIEW.html',updated);
console.log('Published approved R02 entry; previous entry preserved in approval evidence.');
