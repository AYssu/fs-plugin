from pathlib import Path
import hashlib,json,unittest
from urllib.parse import urlsplit
ROOT=Path(__file__).resolve().parents[1]
class CatalogTests(unittest.TestCase):
 def test_published_catalog(self):
  data=json.loads((ROOT/'catalog/index.json').read_text());self.assertEqual(data['schema'],1)
  self.assertEqual(len(data['plugins']),2);p=data['plugins'][0]
  self.assertEqual(p['id'],'fastscan-kernel');self.assertEqual(p['api'],1);self.assertEqual(p['versionCode'],1)
  self.assertEqual([v['id'] for v in p['variants']],['standard','safe','fast'])
  for v in p['variants']:
   a=v['artifacts']['arm64-v8a'];u=urlsplit(a['url']);self.assertEqual(u.scheme,'https');self.assertEqual(u.hostname,'github.com')
   self.assertRegex(a['sha256'],'^[0-9a-f]{64}$');self.assertLess(a['size'],4*1024*1024)
   file=ROOT/'dist/arm64-v8a'/f"libfscan_{v['id']}.so"
   if file.exists():
    b=file.read_bytes();self.assertEqual(len(b),a['size']);self.assertEqual(hashlib.sha256(b).hexdigest(),a['sha256']);self.assertEqual(b[:6],b'\x7fELF\x02\x01');self.assertEqual(int.from_bytes(b[18:20],'little'),183)
  rt=next(x for x in data['plugins'] if x['id']=='rt-hook');self.assertTrue(rt['saveOnly']);self.assertEqual(rt['fileName'],'RThook.zip')
  a=rt['variants'][0]['artifacts']['arm64-v8a'];self.assertEqual(a['size'],16163226);self.assertRegex(a['sha256'],'^[0-9a-f]{64}$');self.assertTrue((ROOT/'dist/RThook.zip').is_file())
 def test_no_extra_executable_types(self):
  text=(ROOT/'catalog/index.json').read_text()
  for forbidden in ['.dex','.apk','.lua','command','postinstall']:self.assertNotIn(forbidden,text)
if __name__=='__main__':unittest.main()
