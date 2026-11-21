"""Checks a converted mod for internal consistency against EU5's own definitions.

Usage: python tools/validate_output.py <converted mod folder> [<EU5 install folder>]

Checks every file is valid UTF-8 with balanced braces, that every country tag, character and
dynasty the mod refers to is defined, that every localisation key it uses exists in every language,
and that each ruler trait passes the allow rules in EU5's in_game/common/traits/00_ruler.txt.
Prints the problems found and exits non-zero if there are any.
"""
import re, os, sys, glob
mod=sys.argv[1].replace(chr(92),'/').rstrip('/')
V=os.path.join(sys.argv[2] if len(sys.argv)>2 else r"C:/Program Files (x86)/Steam/steamapps/common/Europa Universalis V", "game")
# EU5 reads its 1337 start from main_menu/setup/1337, or setup/start before it gave each start date a
# folder of its own; the mod mirrors whichever the game has.
START='1337' if os.path.isdir(os.path.join(V,'main_menu','setup','1337')) else 'start'
S=mod+'/main_menu/setup/'+START+'/'
def read(p):
    b=open(p,'rb').read()
    try: t=b.decode('utf-8')
    except UnicodeDecodeError as e: print('INVALID UTF-8',p,e.start); t=b.decode('utf-8','replace')
    return t.lstrip('\ufeff')
def nocomment(t): return re.sub(r'#[^\n]*','',t)
problems=0
def bad(*a):
    global problems; problems+=1
    if problems<=40: print(' ',*a)
files={p.replace(chr(92),'/'):read(p) for p in glob.glob(mod+'/**/*.*',recursive=True) if p.endswith(('.txt','.yml'))}
for p in files:
    # EU5 reads its start files with a strict reader: a byte order mark is taken for part of the first
    # key, and that whole section is dropped - silently, apart from a line in debug.log.
    if '/setup/'+START+'/' in p and open(p,'rb').read(3)==bytes([0xEF, 0xBB, 0xBF]):
        bad('byte order mark on start file',os.path.basename(p))
for p,t in files.items():
    if p.endswith('.txt'):
        c=nocomment(t)
        if c.count('{')!=c.count('}'): bad('braces',os.path.basename(p),c.count('{'),c.count('}'))
countries=nocomment(files[S+'10_countries.txt'])
tags=set(re.findall(r'^\s{1,2}([A-Z][A-Z0-9]{2})\s*=\s*\{',countries,re.M))
print(len(tags),'countries defined')
# tags referenced
for f,pat in [('12_diplomacy.txt',r'\b(?:first|second)\s*=\s*([A-Z][A-Z0-9]{2})\b'),('16_wars.txt',r'\b(?:country|caller|attacker|defender)\s*=\s*([A-Z][A-Z0-9]{2})\b'),
              ('16_wars.txt',r'name\s*=\s*"([A-Z][A-Z0-9]{2})"'),('27_armies.txt',r'\bcountry\s*=\s*([A-Z][A-Z0-9]{2})\b'),
              ('07_cities_and_buildings.txt',r'\btag\s*=\s*([A-Z][A-Z0-9]{2})\b'),('13_religion.txt',r'\b(?:tag|country)\s*=\s*([A-Z][A-Z0-9]{2})\b'),
              ('15_international_organizations.txt',r'\bleader\s*=\s*([A-Z][A-Z0-9]{2})\b'),('05_characters.txt',r'\btag\s*=\s*([A-Z][A-Z0-9]{2})\b'),
              ('18_opinions.txt',r'\b(?:first|second)\s*=\s*([A-Z][A-Z0-9]{2})\b'),('20_rivals.txt',r'\b(?:first|second)\s*=\s*([A-Z][A-Z0-9]{2})\b')]:
    if S+f not in files: continue
    for t in set(re.findall(pat,nocomment(files[S+f]))):
        if t not in tags: bad('undefined tag',t,'in',f)
# characters
chars_txt=nocomment(files[S+'05_characters.txt'])
def character_ids(text):
    # Every block one brace into character_db is a character, however EU5 indents it.
    ids=set(); depth=0
    for line in nocomment(text).split('\n'):
        if depth==1:
            start=re.match(r'\s*([A-Za-z][A-Za-z0-9_]*)\s*=\s*\{',line)
            if start: ids.add(start.group(1))
        depth+=line.count('{')-line.count('}')
    return ids
chars=character_ids(chars_txt)
# EU5's own 1337 names a few people it never defines; the countries the conversion keeps carry those along.
vanilla_chars=character_ids(read(V+'/main_menu/setup/'+START+'/05_characters.txt'))
print(len(chars),'characters defined')
for ref in set(re.findall(r'\b(?:ruler|heir|character|regent|active_regent|consort)\s*=\s*([A-Za-z][A-Za-z0-9_]*)',countries)):
    if ref not in chars and ref!='random' and ref in vanilla_chars: bad('undefined character in 10_countries',ref)
for ref in set(re.findall(r'\b(?:father|mother|spouse)\s*=\s*([A-Za-z][A-Za-z0-9_]*)',chars_txt)):
    if ref not in chars: bad('undefined family member',ref)
for f in ['11_art.txt','13_religion.txt','15_international_organizations.txt','27_armies.txt']:
    if S+f in files:
        for ref in set(re.findall(r'\b(?:character|artist|leader)\s*=\s*([A-Za-z][A-Za-z0-9_]*)',nocomment(files[S+f]))):
            # An organisation's leader is a country, which the tag check above covers.
            if ref not in chars and not re.fullmatch(r'[A-Z][A-Z0-9]{2}',ref): bad('undefined character',ref,'in',f)
# dynasties
dyn=nocomment(files[S+'04_dynasties.txt'])
dyns=set(re.findall(r'^\s*([A-Za-z][A-Za-z0-9_]*)\s*=\s*\{\s*name',dyn,re.M))
for ref in set(re.findall(r'\bdynasty\s*=\s*([A-Za-z][A-Za-z0-9_]*)',chars_txt)):
    if ref not in dyns: bad('undefined dynasty',ref)
# localisation keys used by the mod
loc={}
for p,t in files.items():
    if p.endswith('.yml'):
        lang=os.path.basename(os.path.dirname(p)); loc.setdefault(lang,set()).update(re.findall(r'^ ([A-Za-z0-9_]+):',t,re.M))
# Loc keys only: character ids like ck3_war_ruler (the ruler of tag WAR) are not localised.
used=set(k for k in re.findall(r'\b(ck3_(?:name|nick|house|war)_[a-z0-9_]+)',chars_txt+nocomment(files[S+'16_wars.txt'])+dyn) if k not in chars)
# Works of art need a name and a description.
for key in re.findall(r'\bkey\s*=\s*(ck3_artifact_[0-9]+)',nocomment(files.get(S+'11_art.txt',''))):
    used.update({key,key+'_desc'})
conv_tags={t for t in re.findall(r'^\t\t([A-Z][A-Z0-9]{2}) = \{ #',files[S+'10_countries.txt'],re.M)}
for lang,keys in sorted(loc.items()):
    miss=[k for k in used if k not in keys]; misst=[t for t in conv_tags if t not in keys]
    if miss or misst: bad(lang,'missing loc keys',len(miss),miss[:3],'tags',len(misst),misst[:3])
# An entry with no text shows as its raw key in game, as a nameless dynasty once did.
for p,t in files.items():
    if p.endswith('.yml'):
        empty=re.findall(r'^ ([A-Za-z0-9_]+):\d* ""\s*$',t,re.M)
        if empty: bad(os.path.basename(p),'empty loc entries',len(empty),empty[:3])
print('localisation languages:',len(loc))

# ruler traits
src=open(V+"/in_game/common/traits/00_ruler.txt",encoding='utf-8-sig').read()
src=re.sub(r'#[^\n]*','',src)
def block(t,start):
    d=1; i=start
    while d: d+={'{':1,'}':-1}.get(t[i],0); i+=1
    return t[start:i-1]
rules={}
for m in re.finditer(r'^(\w+)\s*=\s*\{',src,re.M):
    body=block(src,m.end()); a=re.search(r'\ballow\s*=\s*\{',body)
    rules[m.group(1)]=block(body,a.end()) if a else ''
out=chars_txt
n=0
for blk in re.finditer(r'^\t(ck3_\w+) = \{(.*?)^\t\}',out,re.M|re.S):
    body=blk.group(2); ab=dict(re.findall(r'\b(adm|dip|mil) = (\d+)',body)); traits=re.findall(r'ruler_trait = (\w+)',body)
    for t in traits:
        n+=1; allow=rules.get(t)
        if allow is None: bad('unknown trait',t); continue
        for stat,op,val in re.findall(r'\b(adm|dip|mil|ADM|DIP|MIL)\s*(>=|<=|>|<)\s*(\d+)',allow):
            if not eval(f"{int(ab[stat.lower()])}{op}{val}"): bad(blk.group(1),t,stat,op,val)
        for ex in re.findall(r'NOT\s*=\s*\{\s*has_trait\s*=\s*(\w+)\s*\}',allow):
            if ex in traits: bad(blk.group(1),t,'excludes',ex)
print(n,'ruler traits checked')

# religions: every one the start files name is EU5's or the mod's own, and the mod's have a name in
# every language, an icon, and opinions only of religions that exist.
def religion_keys(paths):
    keys=set()
    for path in paths:
        keys.update(re.findall(r'^([a-z_0-9]+)\s*=\s*\{',nocomment(read(path)),re.M))
    return keys
eu5_religions=religion_keys(glob.glob(V+'/in_game/common/religions/*.txt'))
mod_religion_files=[p for p in files if '/in_game/common/religions/' in p]
mod_religions=religion_keys(mod_religion_files)
known=eu5_religions|mod_religions
for p,t in files.items():
    if '/setup/'+START+'/' in p:
        for ref in set(re.findall(r'\breligion\s*=\s*(?:religion:)?([a-z_0-9]+)',nocomment(t))):
            if ref not in known: bad('undefined religion',ref,'in',os.path.basename(p))
    if '/in_game/setup/countries/' in p:
        for ref in set(re.findall(r'\breligion_definition\s*=\s*([a-z_0-9]+)',nocomment(t))):
            if ref not in known: bad('undefined religion',ref,'in',os.path.basename(p))
for p in mod_religion_files:
    for block in re.finditer(r'\bopinions\s*=\s*\{([^}]*)\}',nocomment(files[p])):
        for ref in re.findall(r'([a-z_0-9]+)\s*=',block.group(1)):
            if ref not in known: bad('opinion of an undefined religion',ref)
for key in mod_religions:
    if key in eu5_religions: bad('religion defined again',key)
    if not os.path.isfile(mod+'/main_menu/gfx/interface/icons/religion/'+key+'.dds'): bad('religion without an icon',key)
    for lang,keys in sorted(loc.items()):
        missing=[k for k in (key,key+'_ADJ',key+'_desc') if k not in keys]
        if missing: bad(lang,'religion without names',missing)
print(len(mod_religions),'religions of the mod\'s own')

print('PROBLEMS:',problems)
sys.exit(1 if problems else 0)
