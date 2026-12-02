"""Read-only source inspection and traceable raster outputs for Inspire."""
import argparse
import hashlib
import json
from pathlib import Path
import sys

try:
    import pymupdf
    from PIL import Image, ImageDraw
except ImportError as exc:
    raise SystemExit('MISSING_DEPENDENCY: use a Python with PyMuPDF and Pillow; see scripts/requirements.txt. ' + str(exc))


def digest(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def writable(p, project=None):
    p = Path(p).resolve()
    if project is not None and not p.is_relative_to(Path(project).resolve()):
        raise ValueError('Output path escapes the selected project')
    if 'approved' in [part.lower() for part in p.parts]:
        raise ValueError('Approved packages are immutable')
    for parent in [p.parent, *p.parents]:
        if (parent / 'REVIEW_SNAPSHOT.json').exists():
            raise ValueError('Prepared review snapshots are immutable; use the current working draft')
    return p


def save_json(p, data):
    Path(p).write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


def inspect_pdf(source):
    source = Path(source).resolve()
    with pymupdf.open(source) as doc:
        if doc.needs_pass:
            raise ValueError('Encrypted PDF requires an authorized unlocked source')
        return dict(source=str(source), sha256=digest(source), page_count=len(doc), metadata=doc.metadata,
                    pages=[dict(physical_page=i + 1, pdf_index=i, pdf_page_label=page.get_label() or None,
                                printed_label=None, width_points=page.rect.width, height_points=page.rect.height)
                           for i, page in enumerate(doc)], model_visual_inspection='NOT_RECORDED')


def render_pages(source, out_dir, pages, dpi=150, source_id='R01', printed=None, project=None):
    source, out = Path(source).resolve(), writable(out_dir, project)
    if out.exists():
        raise FileExistsError('Render output directory already exists; choose a new draft output directory')
    if not isinstance(dpi, int) or not 36 <= dpi <= 600:
        raise ValueError('DPI must be an integer between 36 and 600')
    if not source_id or any(c not in 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_' for c in source_id):
        raise ValueError('Invalid source ID')
    pages = list(dict.fromkeys(pages))
    with pymupdf.open(source) as doc:
        if doc.needs_pass or not pages or any(not isinstance(p, int) or p < 1 or p > len(doc) for p in pages):
            raise ValueError('Pages must be existing physical PDF pages, starting at 1')
        out.mkdir(parents=True)
        result = dict(source_id=source_id, source=str(source), source_sha256=digest(source), page_count=len(doc),
                      dpi=dpi, model_visual_inspection='NOT_RECORDED', pages=[])
        for physical in pages:
            page = doc[physical - 1]
            stem = f'{source_id}-pdf-{physical:03d}'
            image = out / f'{stem}.png'
            pix = page.get_pixmap(dpi=dpi, alpha=False)
            pix.save(image)
            text_file = out / f'{stem}.txt'
            text_file.write_text(page.get_text(), encoding='utf-8')
            item = dict(physical_page=physical, pdf_index=physical - 1,
                        printed_label=(printed or {}).get(physical), pdf_page_label=page.get_label() or None,
                        image=image.name, image_sha256=digest(image), width=pix.width, height=pix.height,
                        width_points=page.rect.width, height_points=page.rect.height, dpi=dpi,
                        coordinate_system='pixels, top-left origin', text_file=text_file.name)
            save_json(str(image) + '.json', dict(**item, source_id=source_id, source=str(source), source_sha256=result['source_sha256']))
            result['pages'].append(item)
        save_json(out / 'SOURCE_MAP.json', result)
        return result


def crop_image(source, output, box, project=None):
    source, output = Path(source).resolve(), writable(output, project)
    if source == output or output.exists():
        raise FileExistsError('Crop output already exists or is the source image')
    if len(box) != 4 or any(not isinstance(n, int) for n in box):
        raise ValueError('Crop box is integer x,y,width,height in original image pixels')
    x, y, width, height = box
    with Image.open(source) as image:
        if min(x, y) < 0 or min(width, height) <= 0 or x + width > image.width or y + height > image.height:
            raise ValueError('Crop rectangle is outside the source image')
        output.parent.mkdir(parents=True, exist_ok=True)
        image.crop((x, y, x + width, y + height)).save(output)
    parent_file = Path(str(source) + '.json')
    parent = json.loads(parent_file.read_text(encoding='utf-8')) if parent_file.exists() else {}
    meta = dict(source_image=str(source), source_image_sha256=digest(source), image=output.name,
                image_sha256=digest(output), box=box, width=width, height=height,
                coordinate_system='pixels, top-left origin', parent=parent, model_visual_inspection='NOT_RECORDED')
    save_json(str(output) + '.json', meta)
    return meta


def contact_sheet(inputs, output, columns=3, thumb_width=320, project=None):
    output = writable(output, project)
    if output.exists():
        raise FileExistsError('Contact sheet output already exists')
    if not inputs or not 1 <= columns <= 8 or not 80 <= thumb_width <= 1000:
        raise ValueError('Contact sheet requires inputs, 1..8 columns and thumbnail width 80..1000')
    thumbs, records = [], []
    for item in inputs:
        item = Path(item).resolve()
        if item == output:
            raise ValueError('Contact sheet cannot overwrite an input')
        with Image.open(item) as im:
            thumb = im.convert('RGB')
            thumb.thumbnail((thumb_width, thumb_width * 2))
            thumbs.append(thumb)
        records.append(dict(path=str(item), sha256=digest(item)))
    cell_height = max(t.height for t in thumbs) + 42
    sheet = Image.new('RGB', (columns * (thumb_width + 20), ((len(thumbs) + columns - 1) // columns) * cell_height), 'white')
    draw = ImageDraw.Draw(sheet)
    for i, (thumb, item) in enumerate(zip(thumbs, inputs)):
        x, y = (i % columns) * (thumb_width + 20) + 10, (i // columns) * cell_height
        draw.text((x, y + 6), Path(item).name, fill='#243f45')
        sheet.paste(thumb, (x, y + 30))
    output.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(output)
    meta = dict(image=output.name, image_sha256=digest(output), inputs=records, columns=columns,
                thumbnail_width=thumb_width, purpose='source locator, not detailed visual verification', model_visual_inspection='NOT_RECORDED')
    save_json(str(output) + '.json', meta)
    return meta


def page_list(value):
    result = []
    for group in value.split(','):
        ends = group.split('-')
        if len(ends) == 1:
            result.append(int(ends[0]))
        elif len(ends) == 2 and int(ends[0]) <= int(ends[1]):
            result.extend(range(int(ends[0]), int(ends[1]) + 1))
        else:
            raise ValueError('Pages must look like 12,14-16')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='command', required=True)
    inspect = sub.add_parser('inspect'); inspect.add_argument('source')
    inspect.add_argument('--out'); inspect.add_argument('--project', default='.')
    render = sub.add_parser('render'); render.add_argument('source'); render.add_argument('--pages', required=True)
    render.add_argument('--out', required=True); render.add_argument('--dpi', type=int, default=150)
    render.add_argument('--source-id', default='R01'); render.add_argument('--printed-labels', help='JSON object mapping physical pages to printed labels')
    render.add_argument('--project', default='.')
    crop = sub.add_parser('crop'); crop.add_argument('source'); crop.add_argument('--box', required=True)
    crop.add_argument('--out', required=True); crop.add_argument('--project', default='.')
    contact = sub.add_parser('contact'); contact.add_argument('inputs', nargs='+'); contact.add_argument('--out', required=True)
    contact.add_argument('--columns', type=int, default=3); contact.add_argument('--thumb-width', type=int, default=320); contact.add_argument('--project', default='.')
    args = parser.parse_args()
    root = Path(args.project).resolve()
    resolve = lambda p: Path(p).resolve() if Path(p).is_absolute() else (root / p).resolve()
    if args.command == 'inspect':
        result = inspect_pdf(resolve(args.source))
        if args.out:
            out = writable(resolve(args.out), root)
            if out.exists():
                raise FileExistsError('Inspection output already exists')
            out.parent.mkdir(parents=True, exist_ok=True); save_json(out, result)
    elif args.command == 'render':
        labels = {int(k): v for k, v in json.loads(args.printed_labels or '{}').items()}
        result = render_pages(resolve(args.source), resolve(args.out), page_list(args.pages), args.dpi, args.source_id, labels, root)
    elif args.command == 'crop':
        result = crop_image(resolve(args.source), resolve(args.out), [int(n) for n in args.box.split(',')], root)
    else:
        result = contact_sheet([resolve(p) for p in args.inputs], resolve(args.out), args.columns, args.thumb_width, root)
    print(json.dumps(result, ensure_ascii=False, indent=2))


if __name__ == '__main__':
    try:
        main()
    except (ValueError, OSError, RuntimeError) as exc:
        print(json.dumps(dict(status='FAIL', error=str(exc)), ensure_ascii=False), file=sys.stderr)
        sys.exit(1)
