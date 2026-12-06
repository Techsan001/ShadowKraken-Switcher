"""Exercise the compiled C title resolver on installed and mounted metadata."""
import ctypes as C,json,sys,tempfile,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from preview import Engine

class GameNameTests(unittest.TestCase):
    def setUp(self):
        self.lib=Engine().lib
        self.lib.sk_game_name_json.argtypes=[C.c_char_p,C.c_char_p,C.c_char_p,C.c_size_t]
        self.lib.sk_game_name_lookup.argtypes=[C.c_char_p,C.c_char_p,C.c_char_p,C.c_size_t]
    def value(self,name='Little Nightmares III'):
        return dict(titleId='PPSA05143',localizedParameters={'defaultLanguage':'en-US','en-US':{'titleName':name}})
    def parse(self,value,cap=256):
        out=C.create_string_buffer(cap);rc=self.lib.sk_game_name_json(json.dumps(value).encode(),b'PPSA05143',out,cap)
        return rc,out.value.decode()
    def test_installed_param_name(self):self.assertEqual(self.parse(self.value()),(0,'Little Nightmares III'))
    def test_french_then_default_language_then_any_available(self):
        value=self.value('English');lp=value['localizedParameters'];lp['fr-FR']={'titleName':'Titre français'}
        self.assertEqual(self.parse(value),(0,'Titre français'))
        lp['fr-FR']['titleName']='  ';lp['defaultLanguage']='de-DE';lp['de-DE']={'titleName':'Deutsch'}
        self.assertEqual(self.parse(value),(0,'Deutsch'))
        del lp['de-DE'];del lp['en-US'];lp['ja-JP']={'titleName':'リトルナイトメア3'}
        self.assertEqual(self.parse(value),(0,'リトルナイトメア3'))
    def test_escaped_quotes_unicode_and_surrogate_pair(self):
        self.assertEqual(self.parse(self.value('L’été "étrange" 🎮')),(0,'L’été "étrange" 🎮'))
    def test_mismatched_title_empty_name_invalid_json_and_small_buffer(self):
        value=self.value();value['titleId']='PPSA12345';self.assertEqual(self.parse(value),(-1,''))
        self.assertEqual(self.parse(self.value('   ')),(-1,''));self.assertEqual(self.parse(self.value(),cap=5),(-1,''))
        out=C.create_string_buffer(256);self.assertEqual(self.lib.sk_game_name_json(b'{',b'PPSA05143',out,256),-1)
    def test_installed_metadata_preferred_and_mounted_fallback(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);app=root/'user/appmeta/PPSA05143/param.json';mounted=root/'system_ex/app/PPSA05143/sce_sys/param.json'
            for path,name in [(app,'Installed title'),(mounted,'Mounted title')]:path.parent.mkdir(parents=True,exist_ok=True);path.write_text(json.dumps(self.value(name)),encoding='utf-8')
            out=C.create_string_buffer(256);lookup=lambda:self.lib.sk_game_name_lookup(str(root).encode(),b'PPSA05143',out,256)
            self.assertEqual(lookup(),0);self.assertEqual(out.value.decode(),'Installed title')
            app.write_text('broken',encoding='utf-8');self.assertEqual(lookup(),0);self.assertEqual(out.value.decode(),'Mounted title')
            mounted.write_text(json.dumps({**self.value(),'titleId':'PPSA12345'}));self.assertEqual(lookup(),-1)
    def test_title_id_cannot_traverse_paths(self):
        out=C.create_string_buffer(256)
        for title in [b'../abc',b'PPSA../..',b'PPSA0514x',b'NPXS40087']:
            self.assertEqual(self.lib.sk_game_name_lookup(b'',title,out,256),-1)

if __name__=='__main__':unittest.main(verbosity=2)
