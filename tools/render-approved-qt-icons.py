"""Render the exact reviewed SVG icon shapes into SDK-independent Qt PNG resources."""
import hashlib, json, pathlib, re
import pymupdf
root = pathlib.Path(__file__).resolve().parent.parent
source = root/'docs/approved/TK-LAYERS-008/SL-R02-P1/ribbon.js'
text = source.read_text(encoding='utf8')
body = re.search(r'const shapes=\{(.*?)\};', text, re.S).group(1)
shapes = dict(re.findall(r"(\w+):'([^']*)'", body))
output = root/'src/ui/resources/approved-icons'
output.mkdir(exist_ok=False)
artifacts = []
for name, shape in shapes.items():
    for size, color, variant in [(27,'#5685a9','large'),(16,'#489c61','small')]:
        svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 32 32" fill="none" stroke="{color}" stroke-width="1.7" stroke-linejoin="round" stroke-linecap="round">{shape}</svg>'
        with pymupdf.open(stream=svg.encode(),filetype='svg') as doc:
            pixmap = doc[0].get_pixmap(matrix=pymupdf.Matrix(size/32,size/32),alpha=True)
            target = output/f'{name}-{variant}.png'
            pixmap.save(target)
        artifacts.append({'path':target.relative_to(root).as_posix(),'sha256':hashlib.sha256(target.read_bytes()).hexdigest()})
(output/'PROVENANCE.json').write_text(json.dumps({'source':source.relative_to(root).as_posix(),'source_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'method':'Exact SVG path strings from frozen B07/R02 ribbon.js rendered by MuPDF at target27/16px; no QtSvg SDK dependency','artifacts':artifacts},indent=2)+'\n',encoding='utf8')
qrc = root/'src/ui/resources.qrc'
original = qrc.read_text(encoding='utf8')
entry = '\n    <qresource prefix="/approved-icons">\n'+''.join(f'        <file alias="{p.name}">resources/approved-icons/{p.name}</file>\n' for p in sorted(output.glob('*.png')))+'    </qresource>\n'
qrc.write_text(original.replace('</RCC>',entry+'</RCC>'),encoding='utf8')
print('Rendered',len(artifacts),'exact reviewed icon variants; recorded provenance.')
