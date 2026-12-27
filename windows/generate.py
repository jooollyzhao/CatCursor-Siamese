"""Build skin resources. Share the release and resource digests with macOS."""
import re, sys, struct
from pathlib import Path

src=Path(__file__).resolve().parent
out=Path(sys.argv[1]).resolve()
out.mkdir(exist_ok=True,parents=True)
def read(p):
    return (src/p).read_text(encoding='utf-8')
palette='\n'.join(read(s) for s in ('../Tint.js','../Color.js','desktop.js'))
digests=dict(re.findall(r'"([^"]+\.js)":"([a-f0-9]{64})"',read('../Colors.swift')))
assert len(digests)==5
store=read('../PlayerStore.swift')
release=re.search(r'"(https://github.com/0xlau/CatCursor/releases/download/(v[0-9.]+)/CatCursor-macOS-universal.zip)"',store)
size=int(re.search(r'static let size = ([0-9_]+)',store)[1])
sha=re.search(r'static let digest = "([0-9a-f]{64})"',store)[1]
pins=['#pragma once',f'constexpr wchar_t releaseURL[]=L"{release[1]}";',
      f'constexpr char releaseVersion[]="{release[2]}";',f'constexpr size_t releaseSize={size};',
      f'constexpr char releaseHash[]="{sha}";',
      'struct Part { const char *name; const char *hash; };','constexpr Part engine[]={']
for name in ('pose.js','rig.js','clips.js','controller.js','overlay.js'):
    pins.append('  {"%s","%s"},'%(name,digests[name]))
pins.append('};')
(out/'pins.h').write_text('\n'.join(pins))
header=['#pragma once']
header+=['constexpr char layout[]=R"page('+read('settings.html')+')page";',
         'constexpr char skin[]=R"skin('+palette+')skin";']
(out/'embedded.h').write_text('\n'.join(header),encoding='utf-8')
# Use the GUIDs from the official Microsoft IDL/C++ header with MinGW.
H=(out/'WebView2.h').read_text(encoding='utf-8-sig')
iid=['#pragma once','template<class T> const GUID& webIID();']
for name in ['ICoreWebView2Environment12','ICoreWebView2_17','ICoreWebView2WebMessageReceivedEventHandler',
             'ICoreWebView2ProcessFailedEventHandler','ICoreWebView2CreateCoreWebView2ControllerCompletedHandler',
             'ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler']:
    uuid=re.search(r'MIDL_INTERFACE\("([a-fA-F0-9-]+)"\)\s+'+name+r'\s*:',H)[1].split('-')
    init=','.join('0x'+u for u in uuid[:3])+',{'+','.join('0x'+u for u in re.findall('..',''.join(uuid[3:])))+'}'
    iid.append('template<> inline const GUID& webIID<'+name+'>(){static const GUID guid={'+init+'};return guid;}')
(out/'wv_iids.h').write_text('\n'.join(iid))
# The existing app icon contains PNG members. Keep the exact bytes, changing only the container.
raw=(src/'../Resources/CatCursor.icns').read_bytes()
members={}
i=8
while i+8<=len(raw):
    length=int.from_bytes(raw[i+4:i+8],'big')
    assert length>=8
    item=raw[i+8:i+length]
    if item.startswith(b'\x89PNG'):
        w=int.from_bytes(item[16:20],'big')
        if 16<=w<=256:members[w]=item
    i+=length
assert len(members)>=3
directory=struct.pack('<3H',0,1,len(members))
data=b''
for w,item in sorted(members.items()):
    directory+=struct.pack('<4B2H2I',w%256,w%256,0,0,1,32,len(item),6+len(members)*16+len(data))
    data+=item
(out/'cat.ico').write_bytes(directory+data)
