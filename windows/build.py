"""Cross-build and package the Windows x64 preview with a pinned Microsoft SDK."""
import argparse,base64,hashlib,subprocess,tempfile,zipfile
from pathlib import Path

VERSION='1.0.2903.40'
URL=f'https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/{VERSION}/microsoft.web.webview2.{VERSION}.nupkg'
SHA512='pDLSrpyma3xyOGXlw3Aowy7XceBdeJbukZzKLVdPCFvyfnn8PrCLylMn6c456ja0TcOOal8IdQCVONDRU2OGkw=='
HERE=Path(__file__).resolve().parent
ZIP='CatCursor-Siamese-Windows-x64-1.2.2-preview.zip'
MINIZ_URL='https://codeload.github.com/richgel999/miniz/zip/refs/tags/3.1.0'
MINIZ_SHA256='89ce8fc6012b1f48407bb1422dd75701bb639e00fc235090cd8b47283fe6197b'
EXE='CatCursor-Siamese.exe'
DLL='WebView2Loader.dll'
TOP='CatCursor-Siamese'
def sdk_files(package):
    if base64.b64encode(hashlib.sha512(package.read_bytes()).digest()).decode()!=SHA512:
        raise ValueError("WebView2 SDK checksum mismatch")
    with zipfile.ZipFile(package) as z:
        assert z.testzip() is None
        return {k:z.read(v) for k,v in {
          'WebView2.h':'build/native/include/WebView2.h',
          DLL:'build/native/x64/WebView2Loader.dll',
          'licenses/WebView2-LICENSE.txt':'LICENSE.txt',
          'licenses/WebView2-NOTICE.txt':'NOTICE.txt'}.items()}
def miniz_files(package,build):
    if hashlib.sha256(package.read_bytes()).hexdigest()!=MINIZ_SHA256:
        raise ValueError("miniz checksum mismatch")
    with zipfile.ZipFile(package) as z:
        for name in ('miniz.h','miniz_common.h','miniz_tdef.h','miniz_tinfl.h','miniz_zip.h',
                     'miniz.c','miniz_tinfl.c','miniz_zip.c'):
            (build/name).write_bytes(z.read('miniz-3.1.0/'+name))
        (build/'miniz_export.h').write_text("#define MINIZ_EXPORT\n")
        return z.read('miniz-3.1.0/LICENSE')
def package_files(build,files,dest,test_release=None):
    exe=(build/EXE).read_bytes()
    assert exe.startswith(b'MZ')
    for src in ('desktop.js','../Tint.js','../Color.js'):
        assert (HERE/src).read_text().encode() in exe,src
    if b'winhttp.dll' not in exe.lower() or 'raw.githubusercontent.com'.encode('utf-16le') in exe:
        raise ValueError('Expected the release downloader')
    if 'https://github.com/0xlau/CatCursor/releases/download/'.encode('utf-16le') not in exe:
        raise ValueError('Missing upstream release URL')
    if test_release:
        with zipfile.ZipFile(test_release) as player:
            for name in ('pose.js','rig.js','clips.js','controller.js','overlay.js'):
                if player.read('Cat Cursor.app/Contents/Resources/'+name) in exe:
                    raise ValueError('Unexpected embedded script '+name)
    files.pop('WebView2.h')
    files[EXE]=exe
    files['licenses/CatCursor-LICENSE.txt']=(HERE.parent/'LICENSE.txt').read_bytes()
    files['licenses/THIRD_PARTY_NOTICES.md']=(
        b"Upstream notice from 0xlau/CatCursor v1.0.2, reproduced below.\n"
        b"This independent Windows skin does not bundle the original animation scripts.\n\n"
        +(HERE.parent/'THIRD_PARTY_NOTICES.md').read_bytes())
    files['使用说明.txt']=(HERE/'使用说明.txt').read_text().replace('\n','\r\n').encode('utf-8-sig')
    dest.mkdir(exist_ok=True,parents=True)
    zipname=ZIP
    archive=dest/zipname
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for name,data in files.items():z.writestr(TOP+'/'+name,data)
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
        assert len(z.namelist())==len(files)
        for name,data in files.items():assert z.read(TOP+'/'+name)==data
    checksum=hashlib.sha256(archive.read_bytes()).hexdigest()
    (dest/(zipname+'.sha256')).write_text(checksum+'  '+zipname+'\n')
    print(archive,archive.stat().st_size,checksum)
def dependency(local,build,name,url):
    if local:return local.resolve()
    target=build/name
    subprocess.run(['curl','-fL','--proto','=https','--retry','3',url,'-o',str(target)],check=True)
    return target
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--sdk',type=Path)
    parser.add_argument('--miniz',type=Path)
    parser.add_argument('--test-release',type=Path,help='Test with a local v1.0.2 ZIP on macOS')
    parser.add_argument('--output',type=Path,default=HERE.parent/'build'/'windows')
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as td:
        build=Path(td)
        files=sdk_files(dependency(args.sdk,build,'sdk.nupkg',URL))
        files['licenses/miniz-LICENSE.txt']=miniz_files(dependency(args.miniz,build,'miniz.zip',MINIZ_URL),build)
        (build/'WebView2.h').write_bytes(files['WebView2.h'])
        cmd=['bash','compile.sh',str(build)]
        if args.test_release:cmd.append(str(args.test_release.resolve()))
        subprocess.run(cmd,cwd=HERE,check=True)
        package_files(build,files,args.output.resolve(),args.test_release)
if __name__=='__main__':main()
