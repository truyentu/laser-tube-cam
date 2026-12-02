# Manual Merge R02 visual review

Final target: qa-a03,20 variants at1366×768/DPR1.116 checks PASS; zero browser
exceptions. Each final image was inspected:15 byte-identical to opened qa-a02,
5changed images directly reopened after final fixes. See VISUAL-QA.json for hashes.

Shell: all8 group bounds/order,296px library,27px layer strip,145px Results/Log,
playback bounds and Results headings exactly equal selected VW DOM geometry.
Visual inspection confirms inherited hierarchy; only documented Nest/mode deltas.
Native source03/04/05/06/07 and manual70/71 were opened. Source fixtures differ;
full native/target scene is CONTEXT_MISMATCH. Font/equivalent icons accepted cosmetic.

Fixed during review: guidance overlapped axes in a01; moved under banner in a02.
Restored complete View menu; empty Result stale selection removed; unavailable
reasons reachable from dropdown; source layers remain after Merge (final a03).
No control clipping, missing mode controls or shell group shifts found in final
scoped captures. HTML geometry is schematic; no Qt/product/OEM acceptance implied.
