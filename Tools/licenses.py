import csv, hashlib, json, pathlib, re, sys
R=pathlib.Path('/home/claude/theobject'); D=pathlib.Path('/home/claude/dl')
sha=lambda p: hashlib.sha256(pathlib.Path(p).read_bytes()).hexdigest()
rows=[('asset','title','author','source','license','sha256 of the downloaded file','used in')]
m=json.load(open(D/'fs/manifest.json'))
sys.path.insert(0,str(R/'Tools/audio'))
src=(R/'Tools/audio/prepare_sounds.py').read_text()
use={}
ns={}
exec(src[src.index('STEPS = {'):src.index('CROSS =')],ns)
for b,v in ns['STEPS'].items(): use.setdefault(v[0],[]).append(b)
use.setdefault(ns['LANDINGS'][0],[]).append('landing'); use.setdefault(ns['DRIPS'][0],[]).append('drip')
for l,v in ns['LOOPS'].items():
    for p in v[0]: use.setdefault(p[0],[]).append(l)
for i in re.findall(r'load\(src, "(\d+)"\)',src): use.setdefault(i,[]).append('gate_mechanical')
for i,u in use.items():
    t=m[i]; assert t['license']=='CC0 1.0',(i,t)
    title,author=re.match(r'Freesound - (.*) by (.*)$',t['title']).groups()
    rows.append((', '.join(u),title,author,t['url'],t['license'],t['sha256'],'SourceAssets/Sounds'))
for z,u in dict(Concrete016='ConcreteWall',Concrete017='ConcreteDark',Concrete034='ConcreteLight',Plaster001='Plaster',Metal009='MetalBrushed',Metal038='MetalDark').items():
    f=[p for p in (D/'ambient').glob(z+'_*.zip')][0]
    rows.append((u,z,'ambientCG.com','https://ambientcg.com/view?id='+z,'CC0 1.0',sha(f),'SourceAssets/Textures/T_%s_*'%u))
for z,u in dict(clean_asphalt='SiteAsphalt',forest_ground_04='SiteSoil',sparse_grass='SiteGrass',brown_mud_rocks_01='SiteGravel').items():
    rows.append((u,z,'Poly Haven','https://polyhaven.com/a/'+z,'CC0 1.0',sha(D/('ph/tex/%s_diffuse_2k.jpg'%z)),'SourceAssets/Textures/T_%s_BC.jpg'%u))
for z,u,f in [('boulder_01','SiteRock, rocks of the epilogue','boulder_01.bin'),('fir_tree_01','trees of the epilogue','fir_tree_01_1k.blend'),('tree_small_02','trees of the epilogue',None),('island_tree_01','trees of the epilogue; leaves and bark of the forest belt',None)]:
    d=D/'ph'/z; p=d/f if f else [q for q in d.glob('*.blend')][0]
    rows.append((u,z,'Poly Haven','https://polyhaven.com/a/'+z,'CC0 1.0',sha(p),('SourceAssets/Textures/T_SiteTrees_BCA.png'+(', T_SiteLeaves_BCA.png, T_SiteBark_BC.jpg' if 'belt' in u else '')) if 'trees' in u else 'SourceAssets/epilogue.tom, T_SiteRock_BC.jpg'))
rows.append(('interface font','Jost*','The Jost* Project Authors (Owen Earl, indestructible type*)','https://github.com/indestructible-type/Jost','SIL Open Font License 1.1',sha(D/'font/Jost.ttf'),'Content/TheObject/Fonts (license text: OFL.txt)'))
for t in json.load(open(R/'SourceAssets/Music/music.json'))['tracks']:
    rows.append((t['id'],t['id'],'supplied by the owner of the project','specification archive 0.6','release clearance pending',t['sha256'],'SourceAssets/Music/'+t['file']))
for p in sorted((R/'SourceAssets/Sounds').glob('[A-Z]*.wav')):
    rows.append((p.stem,p.stem,'generated for the project','specification archive 0.6, tools/generate_signals.py','own work',sha(p),'SourceAssets/Sounds/'+p.name))
rows.append(('SiteBirch','','made for the project','Tools/epilogue/belt.py','own work','','SourceAssets/Textures/T_SiteBirch_BC.jpg'))
rows.append(('Formwork, Flat, RubberPanel, RubberSquare, tiles, water, glass, chrome','','made for the project','Tools/prepare_textures.py, Shaders','own work','',''))
with open(R/'SourceAssets/LICENSES.csv','w',newline='') as f: csv.writer(f,lineterminator='\n').writerows(rows)
print(len(rows),'rows')
