"""Build the same authored/generated content for web, file-safe offline use and agents."""
from pathlib import Path
from datetime import datetime,timezone
import argparse,hashlib,html,json,os,re,shutil,subprocess,sys
from html.parser import HTMLParser
from urllib.parse import urlsplit,urlunsplit
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from mt2fw import packages

LLMS = """# MT2 Mod Framework

> Mod loader and modding API for the game MMORPG Tycoon 2, comparable to BepInEx, MelonLoader or UE4SS. Mods are written in Lua 5.4 or C++. Framework {version}, Lua API {api_version}, native ABI 1, Windows x64 (Steam).

Use only functions from the API reference. A world change is done when mt2.task.wait_action returns the status "confirmed". Never repeat an "unknown" one automatically. Lua mods cannot change the world in co-op.

## Start

- [How mods work](guides/how-mods-work.md): lifecycle, which call goes where, handles, limits, Lua environment. Read this first.
- [First mod](quickstart.md): create, change, reload and share a mod.
- [What you can mod](guides/what-you-can-mod.md): possible and impossible things by goal.
- [Change game values](guides/change-game-values.md): prices, limits, texts, icons and models with `mt2.data`.
- [Cookbook](guides/cookbook.md): short complete mods.
- [Troubleshooting](guides/troubleshooting.md): log files, error messages and codes.
- [Agent guide](agents/start.md): rules for coding agents.

## Guides

- [Windows and apps](recipes/lua-apps.md)
- [Events and shortcuts](guides/events-input.md)
- [Read the world](recipes/world-queries.md)
- [Change the world](guides/world-actions.md)
- [Settings and storage](guides/config-storage.md)
- [Add a 3D model](guides/scenery.md)
- [Hook a game function](experimental/patches.md)
- [C++ plugins](experimental/index.md)
- [Compatibility](compatibility.md)

## Reference

- [API reference](reference/index.md): all functions by topic, one page each with a call example.
- [Events](reference/events.md)
- [Types](reference/types.md)
- [Capabilities](reference/capabilities.md)
- [mod.json](reference/manifests.md)
- [Native C++ API](reference/native.md)

## For tools

- [API JSON](api/{api_version}/api.json): functions, types, capabilities and errors.
- [Gameplay functions](api/experimental/gameplay.json)
- [Patch targets](api/experimental/patches.json)
- [mod.json schema](api/{api_version}/mod.schema.json)
- [This version of the docs](versions/{api_version}/reference/index.md)
"""

def source_pages():return sorted(p for p in (ROOT/'docs').rglob('*.md') if '.vitepress' not in p.parts)

def expand_includes(text,path):
    """Replace VitePress file includes with the code, so plain Markdown readers see it."""
    def code(match):return '```'+match[2]+'\n'+(path.parent/match[1]).resolve().read_text(encoding='utf-8').rstrip()+'\n```'
    return re.sub(r'^<<< (\S+?)\{(\w+)\}$',code,text,flags=re.M)

def markdown_assets(text,relative):
    def replace(match):
        url=urlsplit(match[2]);asset=re.sub(r'^(?:\.{1,2}/)*public/','',url.path)
        target=os.path.relpath(Path(asset),relative.parent).replace('\\','/')
        return match[1]+urlunsplit(('', '', target, url.query, url.fragment))+match[3]
    return re.sub(r'(!?\[[^\]]*\]\()((?:\.{1,2}/)*public/[^\s)]+)(\))',replace,text)
def prepare():
    result=subprocess.run([sys.executable,str(ROOT/'tools/generate_docs.py')],cwd=ROOT)
    if result.returncode:raise RuntimeError('API generation failed')
    result=subprocess.run([sys.executable,str(ROOT/'tools/license_inventory.py')],cwd=ROOT)
    if result.returncode:raise RuntimeError('Dependency notice/integrity check failed')
    shutil.copytree(ROOT/'assets/brand',ROOT/'docs/public/brand',dirs_exist_ok=True)
    media=packages.read_json(ROOT/'docs/media.json')
    captures=ROOT/'artifacts/helper-doc-captures.json'
    if captures.exists():
        for row in packages.read_json(captures):
            row.update(case=row['id'],alt='English helper '+row['id'].replace('-',' '),caption='Real owned English helper capture.')
            if row['id'] not in {item['id'] for item in media['images']}:media['images'].append(row)
    for image in media['images']:
        path=ROOT/'docs'/image['path']
        if not path.is_file():raise RuntimeError('Documented media file missing: '+str(path))
        for field in ('locale','origin','rights','framework_version','alt','caption'):
            if not image.get(field):raise RuntimeError('Media metadata missing '+field+': '+image['id'])
        image['sha256']=hashlib.sha256(path.read_bytes()).hexdigest()
    packages.atomic_json(ROOT/'docs/media.json',media)
    pages=[]
    for path in source_pages():
        source=path.read_text(encoding='utf-8');match=re.search(r'^title:\s*(.+)$',source,re.M)
        title=match[1].strip().strip('"') if match else path.stem
        text=re.sub(r'<[^>]+>',' ',re.sub(r'^---\n.*?\n---\n','',source,flags=re.S))
        pages.append({'title':title,'href':path.relative_to(ROOT/'docs').with_suffix('.html').as_posix(),'text':re.sub(r'\s+',' ',text)})
    (ROOT/'docs/public/search-index.js').write_text('window.MT2FW_SEARCH_INDEX = '+json.dumps(pages,ensure_ascii=False).replace('</','<\\/')+';\n',encoding='utf-8')
    contract=packages.read_json(ROOT/'api/contract.json')
    version=contract['framework_version'];api_version=contract['api_version']
    (ROOT/'docs/public/llms.txt').write_text(LLMS.format(version=version,api_version=api_version),encoding='utf-8')
    (ROOT/'docs/public/media/LICENSE.txt').write_text('Framework UI and original branding: Copyright (c) 2026 DooDesch, MIT.\nOriginal game artwork shown in real MMORPG Tycoon 2 captures retains its respective rights and is not licensed under the framework MIT license.\nNo original game files or private reference icon are redistributed here. See media.json for individual capture cases.\n',encoding='utf-8')
    return pages

class OfflineHTML(HTMLParser):
    def __init__(self,page,root):super().__init__(convert_charrefs=False);self.page=page;self.root=root;self.parts=[]
    def tag(self,tag,attrs,closing=False):
        values=[]
        for key,value in attrs:
            if value is not None and key in ('href','src','action') and value.startswith('/') and not value.startswith('//'):
                url=urlsplit(value);target=self.root/url.path.lstrip('/')
                if not url.path.rsplit('/',1)[-1]:target=target/'index.html'
                value=urlunsplit(('', '',os.path.relpath(target,self.page.parent).replace('\\','/'),url.query,url.fragment))
            values.append(key if value is None else key+'="'+html.escape(value,quote=True)+'"')
        self.parts.append('<'+tag+(' '+' '.join(values) if values else '')+('/>' if closing else '>'))
    def handle_starttag(self,tag,attrs):self.tag(tag,attrs)
    def handle_startendtag(self,tag,attrs):self.tag(tag,attrs,True)
    def handle_endtag(self,tag):self.parts.append('</'+tag+'>')
    def handle_data(self,data):self.parts.append(data)
    def handle_entityref(self,name):self.parts.append('&'+name+';')
    def handle_charref(self,name):self.parts.append('&#'+name+';')
    def handle_comment(self,data):self.parts.append('<!--'+data+'-->')
    def handle_decl(self,data):self.parts.append('<!'+data+'>')

def export_docs(pages,site,offline,markdown):
    # Agent discovery comes from the current contract, including reused HTML builds.
    shutil.copy2(ROOT/'docs/public/llms.txt',site/'llms.txt')
    shutil.copytree(ROOT/'docs/public/api',site/'api',dirs_exist_ok=True)
    # GitHub source links include public/; VitePress copies that directory's contents to the site root.
    for path in site.rglob('*.html'):
        text=path.read_text(encoding='utf-8').replace('href="./public/media/','href="/media/')
        if path==site/'index.html':
            for page in pages:
                source=Path(page['href']).with_suffix('.md').as_posix()
                text=text.replace('href="./'+source+'"','href="'+page['href']+'"')
        path.write_text(text,encoding='utf-8')
    shutil.copytree(site,offline,dirs_exist_ok=True)
    for path in source_pages():
        relative=path.relative_to(ROOT/'docs')
        text=re.sub(r'^---\n.*?\n---\n','',expand_includes(path.read_text(encoding='utf-8'),path),flags=re.S).replace('public/media/','media/')
        for base in (site,offline,markdown):
            for name in (relative,Path('versions')/packages.read_json(ROOT/'api/contract.json')['api_version']/relative):
                target=base/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_text(markdown_assets(text,name),encoding='utf-8')
    for base in (site,offline):
        shutil.copytree(ROOT/'sdk',base/'sdk',dirs_exist_ok=True)
        shutil.copy2(ROOT/'include/mt2fw/plugin.h',base/'sdk/plugin.h')
        shutil.copytree(ROOT/'examples',base/'examples',dirs_exist_ok=True,ignore=shutil.ignore_patterns('build','__pycache__'))
        shutil.copy2(ROOT/'LICENSE',base/'LICENSE')
        shutil.copy2(ROOT/'THIRD_PARTY_NOTICES.md',base/'THIRD_PARTY_NOTICES.md')
        (base/'licenses').mkdir(exist_ok=True)
        for name in ('DOCS_DEPENDENCY_NOTICES.md','docs-dependencies.json','dependencies.json'):
            shutil.copy2(ROOT/'licenses'/name,base/'licenses'/name)
        shutil.copy2(ROOT/'docs/media.json',base/'media.json')
    for path in offline.rglob('*.html'):
        source=path.read_text(encoding='utf-8')
        def strip_script(match):return match[0] if re.search(r'src=["\'][^"\']*(?:search-index|docs-ui)\.js["\']',match[0]) else ''
        source=re.sub(r'<script\b[^>]*>.*?</script>',strip_script,source,flags=re.S|re.I)
        source=re.sub(r'<link\b[^>]*rel=["\']modulepreload["\'][^>]*>','',source,flags=re.I)
        parser=OfflineHTML(path,offline);parser.feed(source);parser.close();path.write_text(''.join(parser.parts),encoding='utf-8')
    for base in (site,offline):
        for path in base.rglob('*.html'):
            relative=path.relative_to(base);md=relative.with_suffix('.md').name
            if (path.with_suffix('.md')).is_file():
                described=os.path.relpath(base/'llms.txt',path.parent).replace('\\','/')
                text=path.read_text(encoding='utf-8').replace('</head>','<link rel="alternate" type="text/markdown" href="'+md+'"><link rel="describedby" href="'+described+'"></head>')
                path.write_text(text,encoding='utf-8')

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--prepare-only',action='store_true');parser.add_argument('--reuse-site',action='store_true');args=parser.parse_args()
    pages=prepare()
    if args.prepare_only:print('info: API, search index, media metadata and llms.txt prepared');return
    logdir=ROOT/'artifacts/docs-build'/datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ');logdir.mkdir(parents=True)
    if not args.reuse_site:
        command=['npm.cmd' if os.name=='nt' else 'npm','run','docs:site']
        with (logdir/'vitepress.log').open('w',encoding='utf-8') as stream:result=subprocess.run(command,cwd=ROOT,stdout=stream,stderr=subprocess.STDOUT)
        if result.returncode:raise RuntimeError('VitePress build failed: '+str(logdir/'vitepress.log'))
    built=ROOT/'docs/.vitepress/dist'
    if not (built/'index.html').is_file():raise RuntimeError('Built documentation site is missing')
    output=ROOT/'dist/docs';site=output/'site';offline=output/'offline';markdown=output/'markdown'
    # Preserve previous outputs as complete snapshots instead of deleting computed trees.
    if output.exists():output.rename(logdir/'previous-output')
    shutil.copytree(built,site);export_docs(pages,site,offline,markdown)
    report={'pages':len(pages),'site':str(site),'offline':str(offline),'markdown':str(markdown),'api_version':packages.read_json(ROOT/'api/contract.json')['api_version']}
    packages.atomic_json(logdir/'result.json',report);packages.atomic_json(ROOT/'artifacts/docs-current.json',report)
    print('info: web/offline/Markdown docs built: '+str(output))
if __name__=='__main__':
    try:main()
    except (OSError,ValueError,RuntimeError) as error:print('error: '+str(error),file=sys.stderr);sys.exit(1)
