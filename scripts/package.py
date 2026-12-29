from pathlib import Path
import re, zipfile, sys
import xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'dist'
NAME='visualization.spectrumaudio'
def package(headers, target, binary):
    apple={'osx-arm64':'osx', 'osx-x86_64':'osx', 'ios-aarch64':'darwin_embedded', 'tvos-aarch64':'darwin_embedded'}
    platform=apple.get(target,'android' if target.startswith('android') else 'windows')
    data=binary.read_bytes()
    if target in apple:
        cpu=0x01000007 if target=='osx-x86_64' else 0x0100000c
        if data[:4]!=bytes.fromhex('cffaedfe') or int.from_bytes(data[4:8],'little')!=cpu or int.from_bytes(data[12:16],'little')!=6:
            raise RuntimeError('Expected a thin Mach-O dylib for '+target)
    elif platform=='android':
        expected={'android-aarch64':183,'android-armv7':40}[target]
        if data[:4]!=b'\x7fELF' or int.from_bytes(data[18:20],'little')!=expected: raise RuntimeError('Unexpected Android architecture')
    else:
        pe=int.from_bytes(data[60:64],'little')
        if data[:2]!=b'MZ' or data[pe:pe+4]!=b'PE\x00\x00' or int.from_bytes(data[pe+4:pe+6],'little')!=0x8664: raise RuntimeError('Unexpected Windows architecture')
    versions=(headers/'kodi/versions.h').read_text(encoding='utf-8-sig')
    if major != '22' or not re.search(r'define\s+ADDON_INSTANCE_VERSION_VISUALIZATION\s+"5[.]0[.]0"',versions):
        raise RuntimeError("Kodi 22 headers required")
    deps=[]
    for key in ('GLOBAL_MAIN','GLOBAL_GUI','INSTANCE_VISUALIZATION'):
        version=re.search(r'#define\s+ADDON_'+('GLOBAL_VERSION_'+key[7:] if key.startswith('GLOBAL_') else 'INSTANCE_VERSION_VISUALIZATION')+r'\s+"([^\"]+)"',versions).group(1)
        depid={'GLOBAL_MAIN':'kodi.binary.global.main','GLOBAL_GUI':'kodi.binary.global.gui','INSTANCE_VISUALIZATION':'kodi.binary.instance.visualization'}[key]
        deps.append(f'<import addon="{depid}" version="{version}"/>')
    manifest=(ROOT/NAME/'addon.xml.in').read_text().replace('@ADDON_DEPENDS@',''.join(deps)).replace('<platform>@PLATFORM@</platform>',f'<platform>{target}</platform>').replace('@PLATFORM@',platform).replace('@LIBRARY_FILENAME@',binary.name)
    ET.fromstring(manifest)
    OUT.mkdir(exist_ok=True)
    dest=OUT/f'{NAME}-1.0.0-Piers-{target}.zip'
    if target in apple:
        dest=OUT/f'{NAME}-1.0.0-Piers-experimental-{target}.zip'
    with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED) as z:
        z.writestr(f'{NAME}/addon.xml',manifest)
        z.write(binary,f'{NAME}/{binary.name}')
        z.write(ROOT/'LICENSE',f'{NAME}/LICENSE')
        for p in (ROOT/NAME/'resources').rglob('*'):
            if p.is_file(): z.write(p,p.relative_to(ROOT).as_posix())
    with zipfile.ZipFile(dest) as z:
        assert not z.testzip()
        assert z.read(f'{NAME}/{binary.name}') == data
        assert ET.fromstring(z.read(f'{NAME}/addon.xml')).find("extension").get("library_"+platform)==binary.name
    print(dest)


if __name__=='__main__':
    _,sdk,target,file,major=sys.argv
    package(Path(sdk),target,Path(file))
