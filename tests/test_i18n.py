"""Console language, complete offline catalogues, message coverage and names."""
import ctypes as C,json,re,sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[1];sys.path.insert(0,str(R/'tools'))
from preview import Engine
from generate_locales import load,CODE_LOCALES,TITLE_TAGS,COMPOSITIONS
class LocalizationTests(unittest.TestCase):
    def setUp(self):
        self.lib=Engine().lib
        for name in ('sk_locale_tag','sk_title_tag','sk_title_fallback_tag','sk_text'):getattr(self.lib,name).restype=C.c_char_p
        self.lib.sk_text.argtypes=[C.c_char_p]
        self.rows=load()
    def tearDown(self):self.lib.sk_set_console_language(2)
    def test_all_console_codes_and_unknown_fallback(self):
        for code,locale in enumerate(CODE_LOCALES):
            self.lib.sk_set_console_language(code);self.assertEqual(self.lib.sk_locale_tag().decode(),locale)
            self.assertEqual(self.lib.sk_title_tag().decode(),TITLE_TAGS[code])
            self.assertEqual(self.lib.sk_text(b'cancel').decode(),self.rows[locale]['strings']['cancel'])
        for code in (-1,31,500):self.lib.sk_set_console_language(code);self.assertEqual(self.lib.sk_locale_tag(),b'en')
    def test_every_catalogue_translates_every_base_key_and_placeholder(self):
        self.assertEqual(len(self.rows),24);base=self.rows['en']['strings']
        for locale,row in self.rows.items():
            self.assertEqual(set(row['strings']),set(base));self.assertEqual(row['direction'],'rtl' if locale=='ar' else 'ltr')
            for key,text in row['strings'].items():self.assertEqual(re.findall(r'\{[^}]+\}',text),re.findall(r'\{[^}]+\}',base[key]))
    def test_no_unknown_literal_keys_in_backend_or_selector(self):
        known=set(self.rows['en']['strings']);used=set()
        for path in (R/'src').glob('*.c'):used.update(re.findall(r'sk_text\("([a-z_]+)"\)',path.read_text(encoding='utf-8')))
        used.update(re.findall(r"\bt\('([a-z_]+)'",(R/'web/app.js').read_text(encoding='utf-8')))
        self.assertTrue(used);self.assertFalse(used-known,used-known)
    def test_translated_formatted_notices_fit_the_core_buffer(self):
        keys={'closing','stopping','waiting','starting','ready','started','launch_failed',*COMPOSITIONS}
        for locale,row in self.rows.items():
            for key in keys:
                text=row['strings'][key].replace('{game}','PPSA05143').replace('{manager}','ShadowMount Plus').replace('{seconds}','15').replace('{version}','0.1.6')
                self.assertLess(len(text.encode('utf-8')),256,(locale,key,len(text.encode('utf-8'))))
    def test_installed_title_follows_console_language_with_regional_fallback(self):
        self.lib.sk_game_name_json.argtypes=[C.c_char_p,C.c_char_p,C.c_char_p,C.c_size_t]
        value=dict(titleId='PPSA05143',localizedParameters={'defaultLanguage':'en-US','en-US':{'titleName':'English'},'fr-FR':{'titleName':'Français'},'de-DE':{'titleName':'Deutsch'},'ar-AE':{'titleName':'العربية'}})
        for code,wanted in [(2,'Français'),(22,'Français'),(4,'Deutsch'),(21,'العربية'),(1,'English')]:
            self.lib.sk_set_console_language(code);out=C.create_string_buffer(256)
            self.assertEqual(self.lib.sk_game_name_json(json.dumps(value).encode(),b'PPSA05143',out,256),0);self.assertEqual(out.value.decode(),wanted)
if __name__=='__main__':unittest.main(verbosity=2)
