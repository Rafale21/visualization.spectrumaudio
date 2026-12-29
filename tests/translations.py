from pathlib import Path
import re
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1] / "visualization.spectrumaudio" / "resources"
xml = ET.parse(root / "settings.xml")
settings = xml.findall(".//setting")
assert len(settings) == 10
keys = {30110,30111}
for setting in settings:
    keys.update(int(setting.get(key)) for key in ("label", "help"))
    keys.update(int(o.get("label")) for o in setting.findall(".//option"))
files = list(root.glob("language/*/strings.po"))
assert len(files) == 26
for file in files:
    records = re.findall(r'msgctxt "#(\d+)"\nmsgid "(.+)"\nmsgstr "(.+)"',file.read_text())
    assert len(records) == len(keys) and {int(r[0]) for r in records} == keys, file
print(len(files), "locales;",len(keys),"messages each")

for s in settings:
    assert s.find("control").get("type") == "spinner"
    values = [int(o.text) for o in s.findall("constraints/options/option")]
    assert len(set(values)) == len(values) and int(s.findtext("default")) in values
    if s.get("id") == "minHz":
        assert values == list(range(0,101,10)) + list(range(150,1001,50))
        assert s.findtext("default") == "30"
    if s.get("id") in ("brightness","floor","ceiling"):
        assert all(b-a == 5 for a,b in zip(values, values[1:]))
