from pathlib import Path
import base64, sys
wasm = base64.b64encode(Path(sys.argv[1]).read_bytes()).decode()
html = Path('web.html').read_text(encoding='utf8').replace('@@WASM@@', wasm)
display = base64.b64encode(Path(sys.argv[2]).read_bytes()).decode()
html = html.replace('@@DISPLAY@@', display)
notice = Path('.agents/skills/blood/LICENSE').read_text(encoding='utf8')
Path('Genesis.html').write_text(html + '\n<!-- Blood runtime\n' + notice + '-->\n', encoding='utf8')
