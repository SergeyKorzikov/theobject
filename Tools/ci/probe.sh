#!/bin/bash
# Where does the Metal backend come from?
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine
echo "== FMetalCodeBackend"; grep -rln 'FMetalCodeBackend' Source | head; grep -rn 'FMetalCodeBackend' Source --include=*.cpp | head -5
ls -la Source/ThirdParty/hlslcc/hlslcc Source/ThirdParty/hlslcc/hlslcc/* 2>/dev/null | head -60
find Source/ThirdParty -iname '*spirv*' -maxdepth 3 | head
gh release download 4.27.2-release --repo EpicGames/UnrealEngine --pattern Commit.gitdeps.xml --dir /tmp/dep
python3 - <<'PY'
import xml.etree.ElementTree as E, collections
r=E.parse('/tmp/dep/Commit.gitdeps.xml').getroot(); print(r.attrib)
files=[f.attrib for f in r.find('Files')]; blobs={b.attrib['Hash']:b.attrib for b in r.find('Blobs')}; packs={p.attrib['Hash']:p.attrib for p in r.find('Packs')}
print(len(files),len(blobs),len(packs), files[0], next(iter(blobs.values())), next(iter(packs.values())))
def show(pat,n=40):
    k=0
    for f in files:
        if all(p.lower() in f['Name'].lower() for p in pat):
            print(f['Name'], blobs[f['Hash']]['Size']); k+=1
            if k>=n: break
show(['hlslcc'],60); show(['spirv-reflect'],20); show(['spirvreflect'],20)
def mac(n):
    l=n.lower(); return '/mac/' in l or '/osx/' in l or 'macosx' in l or '/macos/' in l or '/mac_' in l
tot=collections.Counter(); cnt=collections.Counter(); ps=set()
for f in files:
    if mac(f['Name']):
        k='/'.join(f['Name'].split('/')[:5]); tot[k]+=int(blobs[f['Hash']]['Size']); cnt[k]+=1; ps.add(blobs[f['Hash']]['PackHash'])
for k,v in tot.most_common(90): print('%8.1f MB %5d %s'%(v/1e6,cnt[k],k))
print('packs',len(ps), sum(int(packs[p]['CompressedSize']) for p in ps)/1e6,'MB compressed')
PY
