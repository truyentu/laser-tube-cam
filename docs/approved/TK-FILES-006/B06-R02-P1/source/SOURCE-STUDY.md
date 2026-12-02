# B06 Files / Export R02 — source dossier

2026-11-10. 44 actual native PNGs opened. Manual text and full physical page images73–75 opened (printed labels match), SHA256 25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8; edition/build match UNKNOWN.

## OBSERVED
- Retained CircleD100/t2/L100 demand3: lockedrow0 onepart/stock6000/remnant5900/util1.667%; currentrow1 twoparts/6000/5798/3.367%, usedspan202 includes gap2. No geometry/demand/Nest changes in B06.
- File popup02 shows Export/Nesting report; Export dropdown03 opens Export processing task package. Save As04–07 Task package filter; dropdown has one type; Cancel returns unchanged.
- Results context08–10: Export nesting result has current/selected/all. Current Save As uses .epf filter. Corrected physical filename18–20 produced39949-byte scratch EPF; actual full path in native success log.
- Parts blue export button21–25 opens Select folder, offers .epf/.eedf. EEDF item outside pinned source bounds was not clicked. Escape28 then Cancel29; no part export.
- No checked result: Export selected30–32 closes menu silently, no dialog/error/new file. Check row0 (33) also makes it current; click row1 (34) retains checkedrow0 and selects twopart current context.
- As task package submenu36 offers Select nesting result / All nesting result only. Selected37 reaches Save As Task package; resumed capture38/Cancel39. All41–44 Save As and physical typing created47611-byte scratch EPF; native log confirms path, same fixture metrics.
- Final45–46 restores both result checkboxes unchecked, row1 current, no modal and source stopped. Checking/unchecking native row0 changes current context, so row1 was explicitly reselected.
- Initial WM_SETTEXT filename13 displayed intended scratch path, but Save14 wrote original Documents filename. Original outside file preserved; exact copy in scratch. Corrected Unicode filename typing establishes subsequent scratch writes. No replay after wrong after-title, stale refusal or quota interruption.

## MANUAL
- PDF73: export processing task package combines all nesting results in .epf; downstream machining plan displays processed/total repeats. Downstream app not operated.
- PDF74: single nesting result export; image shows current/selected/all result context menu and .epf/.eedf filter.
- PDF75: part drawing .eedf reopens in TubeKit; .epf produces a single-part nesting result for TubeHMI. Part drawing and result/task package differ.

## PROPOSED / OPEN
- Manual edition/build match UNKNOWN. The retained app session was identified earlier as2.0.0.53437; About was not rechecked.
- Project New/Open/Save and dirty prompts were not found on inspected native surfaces. This is not proof of global absence. Target project actions, tab-only .review.json retention and filename validation remain PROPOSED.
- Native current-result and all-results task-package exports created new EPF files. File length/hash/log are verified; proprietary payload, result membership, units, layers, normals, toolpaths, repetitions and downstream/round-trip acceptance remain OPEN. No decryption attempted.
- Checked result task-package scope reached Save As and was canceled. Native export-selected with none checked silently closed the menu. Target explicit error is a deliberate PROPOSED adaptation. Target checkbox changes do not change current result; native checkbox click did.
- Parts export folder dialog offers .epf/.eedf, then canceled. Actual part EEDF generation/reimport remains OPEN. Part drawing and task/nesting package are separate source concepts.
- Target .ltcp follows ADR-002/003, is a human-readable summary in this HTML only. No LTCP specification, serializer, parser, disk write, CAD/Craft geometry, layers/normals/toolpath output or machine-ready file is implemented.
- Snapshot is a page-local deep copy of demand/results/stock/order/stale/config/current context, excludes selection/checks/playback/CAD/Craft. Reload loses it. Open fixture intentionally offers a separate static three-profile fixture.
- Native input uses authorized TubeKit-only Win32/Pillow fallback. Modern Save As initially ignored WM_SETTEXT binding and created one new Documents EPF; preserved unchanged. Guarded Unicode typing fixed subsequent scratch saves. Native Computer Use capture is still NOT_FIXED.
- No Qt/CAM implementation, machine connection/operation, production solver or toolpath/time/collision acceptance. Seven selected baselines remain immutable; B06 UI/functions NOT_REVIEWED.

## File effects and preserved defect
Outside new file: C:/Users/admin/Documents/Circle D100 Thickness2_Nest_Nest1.epf,39948bytes, SHA256 1220C19913842CE5FE5FD93ABBC556B792CA8B80329EFD8707E969B600813120. Preserved unchanged. Initial setter screenshot is not proof of intended file destination. Subsequent export-filename uses pinned Edit1001 nested ComboBox0 in exact Save As root, GUI thread focus guard, EM_SETSEL and SendInput Unicode; readback and separately confirmed actual path. Export command allows only new .epf/.eedf in fixed B06 scratch. No decryption/parser or proprietary compatibility claim.

- files/native-all-package.epf · 47611bytes · SHA256 8266B92D3CF2E5F7B3E1CDE4CE37BD995084B70E93CCE4F1BD35FCD20B144CE7 · OPAQUE / NOT_VALIDATED
- files/native-current-keyboard.epf · 39949bytes · SHA256 6D8F1C1B827AEDC1C5E67B3F46C2085FF53F00B2CEB0ACBBB0D548935E177347 · OPAQUE / NOT_VALIDATED
- files/unexpected-documents-current.epf · 39948bytes · SHA256 1220C19913842CE5FE5FD93ABBC556B792CA8B80329EFD8707E969B600813120 · OPAQUE / NOT_VALIDATED

## Control provenance
Actual frame identity/hash/window metadata and single-attempt receipts accompany PNGs. Snapshot120sec guard retained;22 expected after-title wrong (actual Select folder),26 stale refused before input. One auto-review quota refusal later resolved through same authorized route after user continuation; no bypass. Pure helper suite22 tests PASS after missing-feature failures and actual WM_SETTEXT mismatch reproduction. Official references inspected: [GetGUIThreadInfo](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getguithreadinfo), [GUITHREADINFO](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-guithreadinfo), [KEYBDINPUT](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-keybdinput), [EM_SETSEL](https://learn.microsoft.com/en-us/windows/win32/controls/em-setsel). No OS/UAC/security/hardware changes.

## Inventory
- 01-ready.png · 1382×744 · 85CFF6B62076BEBFC32A76BC19F292BEDD5D29E29BD423E0705D5E6937C582DF
- 02-file-ribbon.png · 1382×744 · 84B81C9FCC8F5776E8F5D2B1EDB5DBDFBF3586B5A450942F466C12E894E26DB6
- 03-export-menu.png · 1382×744 · 8BCADD948F4228001F1C9FBB54434B2AE1FA03916C06E6377D1183ECFCE7A930
- 04-task-save-as.png · 683×480 · A5BCA02C99E15326CD5916F452E1BE16FD5BB52854BAFA2428B3069140E30EDE
- 05-task-types.png · 683×480 · 75B8C548A22AB56EE233F8A61DEA89CE9903D20742D4D1BA56D4B6F7B10922E5
- 06-task-types-closed.png · 683×480 · BECE735C8DAD6C2BF2981D7C3C49707050FDD62A1E54A96B6BEF59A549D06EBA
- 07-task-cancel.png · 1382×744 · DAB8BB595F516417757CD73A0CE13313085E976C44A508B3987B642E8FAB10B0
- 08-result-menu.png · 1382×744 · 4F0012761433D26904CA51A473FEFB00B46423904A0DD1950623DFF1E1A12F87
- 09-result-export-scopes.png · 1382×744 · 255EDAEF77ECA79A2567743CFDD1B333B3112C8DD7CDED896368DB75240E5AD3
- 10-current-result-save.png · 683×480 · 0B1B046EEB9354734BAFAFDC8179A4D24A219EB0B41FB9F9E48400276B6279E9
- 11-current-save-pinned.png · 683×480 · 0B1B046EEB9354734BAFAFDC8179A4D24A219EB0B41FB9F9E48400276B6279E9
- 12-save-as-edit-observed.png · 683×480 · 0B1B046EEB9354734BAFAFDC8179A4D24A219EB0B41FB9F9E48400276B6279E9
- 13-current-output-name.png · 683×480 · 9C5B06D09E170F8AA2AAFA89092929B9DD7E53AED323B57BD8D06530B9CC6D10
- 14-current-file-saved.png · 1382×744 · 059B032D25A15653CE7BAC19557FD9497D3420E849B2C50F770F23B3832B14F7
- 15-main-after-path-diagnostic.png · 1382×744 · 319E00C1F16FFDE46AC51881CB9F7CA69174520128EF3FD0587B4BEDA6EFC0E9
- 16-result-menu-retry.png · 1382×744 · 0E28643ED41975F4AE6D5CA7B5EB39881A1BF5FDA46C3610C6C4EAD9B50B2F83
- 17-scopes-retry.png · 1382×744 · 3D341D574ECE85EF0CD5EF40D2ACC08BBD55676FD148BE53430468BD614C0E23
- 18-current-focus-before-typing.png · 683×480 · 9BA32D4CC194A858086AAD386FF841A749D8B570778C1003784FAFF281D06DFF
- 19-keyboard-output-name.png · 683×480 · 769D0AB6425537CD27FF535ECC4F9F705BC02F80B4CC7301F097602F9004362E
- 20-keyboard-save-result.png · 1382×744 · 621FEF24AD92C957712503C5EB7D870D8B1BB461CA375BF2900B2DA38214DC34
- 21-part-menu.png · 1382×744 · 43887098808E10C822BCB93A67759892FE8039F4334C023D5F8F978F7DC10F39
- 23-parts-folder-dialog.png · 683×480 · C1CBCF1BC4D7AB28C7ED1BF67887479DEBDC213CC0398B3FD40EEE9FFA9DE4B7
- 24-parts-output-folder.png · 683×480 · 4F9DD67FAE71D3F10F40454F709478AE68E5B62281E4ABB5464B79B00C82DB79
- 25-parts-format-options.png · 683×480 · C66D610EEF50AF2D897362539DC051F5E4609AE2D2807435BE6B01EFA92C0144
- 27-folder-fresh.png · 683×480 · C66D610EEF50AF2D897362539DC051F5E4609AE2D2807435BE6B01EFA92C0144
- 28-folder-dropdown-closed.png · 683×480 · 4108A6F711FED3264AB183CE71FC5CF7AED63A26F740AE75872B0C83B257C02D
- 29-parts-export-cancel.png · 1382×744 · 7CFD3ABE7E8D88595709E607AA27B7F2586AC002A18234EA0474310C074E021A
- 30-results-selected-menu.png · 1382×744 · 50D94E58EC8CBFA5636669E500D8885D84EDDF1BBF804BE57A3167FCB3E21DE0
- 31-selected-scopes.png · 1382×744 · 2A573E19D011E878E54E39A1D345ED8F2A552EA6A5DF367154F80C0339AC2A08
- 32-no-checked-export.png · 1382×744 · BD8A40A9836C29EFCFEC60EFC689AAD2CAFFCE6947B81EE8EF750343C0457001
- 33-one-result-checked.png · 1382×744 · E10DC50944AF1BC61871A7A0ACEE3069E5DA7B7227F4B0DA7BD42028AE76ACE6
- 34-current-vs-checked.png · 1382×744 · EDD6DE82390DF02BC8CE22DDC212A30CFBF597E04A75533FA686C8089E49DB22
- 35-checked-task-menu.png · 1382×744 · 51A427D796ADC13B0704415E6EB2EE0C832036C9F3A6E5AF0517AAD0D93F7900
- 36-task-scopes.png · 1382×744 · 9019FBA05B2EE3A6E0AD3FD323299CE3D0ECCCC6F457F9AE5F69A95B5C5D8C38
- 37-selected-package-save-as.png · 683×480 · 5A8D30708E9981D92D37AFFB86F1F2832CBE716D9497F112773FF793D038C924
- 38-resumed-save-as.png · 683×480 · 5A8D30708E9981D92D37AFFB86F1F2832CBE716D9497F112773FF793D038C924
- 39-selected-package-cancel.png · 1382×744 · 614C812309DD9C1DC0C676A8BD634D410F8F076DF0B344870C6501CC1E0C9105
- 40-all-package-context.png · 1382×744 · 1F43F850D09F780997E837A21BABB599D457F4B222EABD1D941F0702CBD1F97E
- 41-all-package-scopes.png · 1382×744 · EB2E912E76911A31D19F7F760FDD3E1D0CF56AF728AC3643D46B7EAC5EA8685A
- 42-all-package-save-as.png · 683×480 · 5A8D30708E9981D92D37AFFB86F1F2832CBE716D9497F112773FF793D038C924
- 43-all-package-filename.png · 683×480 · E6606924DE2E0D910F47FC4DEF3812ED628C9CC19B9580782DE6E84D8C766FB4
- 44-all-package-saved.png · 1382×744 · 92E6866A5497C959282E5AF42722C02E915029512FB21768F607F36B9E6F87CC
- 45-unchecked-restored.png · 1382×744 · 6892AC3F9F8F351C77A5C35D859FAC991D39A7710AFB5AC0A5E4C3C541905B20
- 46-final-ready.png · 1382×744 · B22F938B8D9E37524B535C47BFC20C59F1FE86AA93846AD4AD4A037FA6D84FBD
