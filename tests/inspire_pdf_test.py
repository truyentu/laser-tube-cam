import hashlib
import importlib.util
import json
from pathlib import Path
import unittest
import uuid

ROOT = Path(__file__).resolve().parents[1]
HELPER = ROOT / 'docs/skills/inspire/scripts/pdf.py'
SOURCE = ROOT.parent.parent / 'pressbrake/docs/references/manuals/cybtouch-v16.pdf'

class PDFHelpers(unittest.TestCase):
    def setUp(self):
        self.assertTrue(HELPER.exists(), 'Missing executable PDF helper')
        spec = importlib.util.spec_from_file_location('inspire_pdf', HELPER)
        self.api = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.api)
        self.out = ROOT / 'debug_output/inspire-upgrade/pdf-tests' / uuid.uuid4().hex
        self.out.mkdir(parents=True)

    def test_inspect_keeps_physical_pages_and_original_bytes(self):
        before = hashlib.sha256(SOURCE.read_bytes()).hexdigest()
        data = self.api.inspect_pdf(SOURCE)
        self.assertEqual(data['page_count'], 96)
        self.assertEqual(data['pages'][0]['physical_page'], 1)
        self.assertEqual(data['pages'][0]['pdf_index'], 0)
        self.assertEqual(before, hashlib.sha256(SOURCE.read_bytes()).hexdigest())
        self.assertEqual(data['sha256'], before)

    def test_render_records_explicit_printed_label_and_never_claims_visual_inspection(self):
        result = self.api.render_pages(SOURCE, self.out / 'pages', [84], dpi=72, source_id='R01', printed={84:'85/97'})
        p = result['pages'][0]
        self.assertEqual(p['physical_page'], 84)
        self.assertEqual(p['pdf_index'], 83)
        self.assertEqual(p['printed_label'], '85/97')
        self.assertEqual(result['model_visual_inspection'], 'NOT_RECORDED')
        from PIL import Image
        with Image.open(self.out / 'pages' / p['image']) as image:
            self.assertEqual(list(image.size), [p['width'],p['height']])
        self.assertTrue((self.out / 'pages' / p['text_file']).exists())

    def test_invalid_pages_fail_before_output_creation(self):
        with self.assertRaises(ValueError):
            self.api.render_pages(SOURCE, self.out / 'bad', [0], dpi=72)
        self.assertFalse((self.out / 'bad').exists())

    def test_render_does_not_replace_an_existing_directory(self):
        self.api.render_pages(SOURCE, self.out / 'pages', [1], dpi=72)
        with self.assertRaises(FileExistsError):
            self.api.render_pages(SOURCE, self.out / 'pages', [2], dpi=72)

    def test_crop_uses_pixel_coordinates_and_preserves_parent_provenance(self):
        result=self.api.render_pages(SOURCE,self.out/'pages',[84],dpi=72)
        image=self.out/'pages'/result['pages'][0]['image']
        meta=self.api.crop_image(image,self.out/'crop.png',[10,20,100,80])
        from PIL import Image
        with Image.open(self.out/'crop.png') as cropped:
            self.assertEqual(cropped.size,(100,80))
        self.assertEqual(meta['coordinate_system'],'pixels, top-left origin')
        self.assertEqual(meta['parent']['physical_page'],84)
        with self.assertRaises(ValueError):
            self.api.crop_image(image,self.out/'outside.png',[-1,0,50,50])

    def test_contact_sheet_labels_and_hashes_actual_inputs(self):
        from PIL import Image
        source=self.out/'sample.png'
        Image.new('RGB',(50,20),'white').save(source)
        meta=self.api.contact_sheet([source],self.out/'contact.png',columns=2,thumb_width=120)
        self.assertEqual(meta['inputs'][0]['sha256'],hashlib.sha256(source.read_bytes()).hexdigest())
        self.assertEqual(meta['model_visual_inspection'],'NOT_RECORDED')
        self.assertTrue((self.out/'contact.png').exists())

    def test_approved_outputs_are_protected(self):
        with self.assertRaises(ValueError):
            self.api.render_pages(SOURCE,self.out/'approved/UI01/B01',[1],dpi=72)

if __name__ == '__main__':
    unittest.main()
