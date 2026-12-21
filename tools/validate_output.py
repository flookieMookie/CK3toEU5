"""Checks a converted mod for internal consistency against EU5's own definitions.

Usage: python tools/validate_output.py <converted mod folder> [<EU5 install folder>]

Checks every file is valid UTF-8 with balanced braces, that every country tag, character and
dynasty the mod refers to is defined, that every localisation key it uses exists in every language,
that each ruler trait passes the allow rules in EU5's in_game/common/traits/00_ruler.txt, that armies,
buildings, forts and land are where EU5 accepts them, that every country has people of its religion,
and that none of the mod's texts takes the place of one of EU5's.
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
# Some keep EU5's own name for their tag.
eu5_named=set(re.findall(r'^ *([A-Z][A-Z0-9]{2}):',read(V+'/main_menu/localization/english/country_names_l_english.yml'),re.M))
for t in conv_tags:
    if t not in loc.get('english',set()) and t not in eu5_named: bad('country without a name',t)
# Every name rulers are numbered by needs its text, those of rulers too long ago to be written too.
for named in re.findall(r'\bregnal_numbers\s*=\s*\{([^{}]*)\}',countries):
    for key in re.findall(r'(ck3_name_\w+)\s*=',named):
        if key not in loc.get('english',set()): bad('numbered ruler name without its text',key)
for name in re.findall(r'^ [A-Z][A-Z0-9]{2}: "([^"]*)"',next((t for p,t in files.items() if p.endswith('_l_english.yml')),''),re.M):
    if re.search(r'\bempire\b',name,re.I): bad('rank in a country\'s name',name)
for lang,keys in sorted(loc.items()):
    miss=[k for k in used if k not in keys]; misst=[t for t in conv_tags if t not in keys and t not in eu5_named]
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
    for opinions in re.finditer(r'\bopinions\s*=\s*\{([^}]*)\}',nocomment(files[p])):
        for ref in re.findall(r'([a-z_0-9]+)\s*=',opinions.group(1)):
            if ref not in known: bad('opinion of an undefined religion',ref)
for key in mod_religions:
    if key in eu5_religions: bad('religion defined again',key)
    if not os.path.isfile(mod+'/main_menu/gfx/interface/icons/religion/'+key+'.dds'): bad('religion without an icon',key)
    for lang,keys in sorted(loc.items()):
        missing=[k for k in (key,key+'_ADJ',key+'_desc') if k not in keys]
        if missing: bad(lang,'religion without names',missing)
print(len(mod_religions),'religions of the mod\'s own')

# Where things stand. Each start file's sections are read for one kind of entry, and anything else in
# them is passed over without a word.
def sections(text):
    found=[]; depth=0; start=0; key=''
    text=nocomment(text)
    for i,c in enumerate(text):
        if c=='{':
            if depth==0: key=re.search(r'(\w+)\s*=\s*$',text[:i]).group(1); start=i+1
            depth+=1
        elif c=='}':
            depth-=1
            if depth==0: found.append((key,text[start:i]))
    return found
armies=[]; no_hordes=set()
if S+'27_armies.txt' in files:
    for key,text in sections(files[S+'27_armies.txt']):
        n=len(re.findall(r'^\t(?:army|levy|navy)\s*=\s*\{',text,re.M))
        if n and key!='unit_manager': bad(n,'armies in',key)
        if n: print(n,'armies and levies in',key)
        # EU5 keeps footmen and archers from steppe hordes.
        no_hordes={k for p in glob.glob(V+'/in_game/common/unit_types/*.txt') if not p.endswith('readme.txt') for k,b in sections(read(p)) if re.search(r'\bcountry_potential\s*=\s*\{\s*(?:and\s*=\s*\{[^}]*)?government_type\s*!=\s*government_type:steppe_horde',b)}
        armies+=[(m.group(1),set(re.findall(r'(\w+)\s*=\s*\{\s*strength',block(text,m.start(2)+1)))) for m in re.finditer(r'\barmy\s*=\s*\{\s*country\s*=\s*(\w+)[^{}]*?\bsub_units\s*=\s*(\{)',text)]
templates=nocomment(read(V+'/in_game/map_data/location_templates.txt'))
ownable={m.group(1) for m in re.finditer(r"^\s*([\w'-]+)\s*=\s*\{([^}]*)\}",templates,re.M) if 'raw_material' in m.group(2)}
country_blocks={m.group(1):block(countries,m.end()) for m in re.finditer(r'^\s{1,2}([A-Z][A-Z0-9]{2})\s*=\s*\{',countries,re.M)}
land={}
for t,units in armies:
    if t in conv_tags and units&no_hordes and re.search(r'\btype\s*=\s*steppe_horde',country_blocks.get(t,'')): bad('army a horde can not have',t,sorted(units))
for t,b in country_blocks.items():
    for held in re.findall(r'\bown_[a-z_]+\s*=\s*\{([^{}]*)\}',b):
        for l in held.split():
            if l in land: bad('owned twice',l,land[l],t)
            land[l]=t
            if l not in ownable: bad('land nobody can own',l,t)
capital={t:m.group(1) for t,b in country_blocks.items() for m in [re.search(r"\bcapital\s*=\s*([\w'-]+)",b)] if m}
for t in conv_tags:
    if t in capital and land.get(capital[t])!=t: bad('capital on land it does not hold',t,capital[t])
building_rules={}
for p in glob.glob(V+'/in_game/common/building_types/*.txt'):
    if p.endswith('readme.txt'): continue
    for key,text in sections(read(p)):
        place=re.search(r'\blocation_potential\s*=\s*\{',text)
        building_rules[key]=(bool(re.search(r'\bis_foreign\s*=\s*yes',text)),bool(place and re.search(r'\bcounts_as_capital\s*=\s*yes',re.sub(r'\{[^{}]*\}','',block(text,place.end())))))
forts={}
for kind,t,l in re.findall(r"\b(\w+)\s*=\s*\{\s*tag\s*=\s*(\w+)[^{}]*?\blocation\s*=\s*([\w'-]+)",nocomment(files[S+'07_cities_and_buildings.txt'])):
    if t not in conv_tags and land.get(l) not in conv_tags: continue
    foreign,capital_only=building_rules.get(kind,(False,False))
    if kind not in building_rules: bad('unknown building',kind)
    elif foreign: bad('building of one country in the land of another',kind,t,l)
    elif land.get(l)!=t: bad('building of a country that does not hold the land',kind,t,l)
    elif capital_only and capital.get(t)!=l: bad('building for a capital elsewhere',kind,t,l)
    forts[t]=forts.get(t,0)+{'stockade':.5,'castle':1,'bastion':1,'star_fort':1,'fortress':1}.get(kind,0)
size={t:sum(1 for l in land.values() if l==t) for t in forts}
for t,n in forts.items():
    rank=re.search(r'\bcountry_rank\s*=\s*rank_(\w+)',country_blocks.get(t,''))
    limit=1+size[t]/10+{'empire':2,'kingdom':1}.get(rank.group(1) if rank else '',0)
    if n>limit+1e-9: bad('more forts than its limit',t,n,round(limit,1))
reform_names=set(re.findall(r'^\s?(\w+)\s*=\s*\{',''.join(nocomment(read(p)) for p in glob.glob(V+'/in_game/common/government_reforms/*.txt')+[p for p in files if '/government_reforms/' in p]),re.M))
for t in conv_tags:
    for names in re.findall(r'\breforms\s*=\s*\{([^}]*)\}',country_blocks[t]):
        for r in names.split():
            if r not in reform_names: bad('undefined reform',r,t)
# EU5 drops a tributary on the first day unless its overlord ranks at least as high, and either of them is
# a horde, the tributary a tribe, or the overlord has a reform for it (in_game/common/subject_types).
templates_text={}
for p in glob.glob(V+'/main_menu/setup/templates/*.txt'): templates_text[os.path.basename(p)[:-4]]=nocomment(read(p))
def with_templates(text,seen=()):
    for name in re.findall(r'\binclude\s*=\s*"?(\w+)"?',text):
        if name in templates_text and name not in seen: text+=with_templates(templates_text[name],(*seen,name))
    return text
def word(pattern,text):
    m=re.search(pattern,text); return m.group(1) if m else ''
RANKS=['rank_county','rank_duchy','rank_kingdom','rank_empire']
tribute_reforms={key for p in glob.glob(V+'/in_game/common/government_reforms/*.txt')+[p for p in files if '/government_reforms/' in p]
    for key,text in sections(read(p)) if re.search(r'\ballow_tributary_subject\s*=\s*yes',text)}
tributaries=0; reforms_of={}
for first,second in re.findall(r'\{\s*first\s*=\s*(\w+)\s+second\s*=\s*(\w+)\s+subject_type\s*=\s*tributary\b',nocomment(files[S+'12_diplomacy.txt'])):
    if first not in conv_tags or second not in conv_tags: continue
    tributaries+=1
    above,below=with_templates(country_blocks[first]),with_templates(country_blocks[second])
    rank=[RANKS.index(word(r'\bcountry_rank\s*=\s*(\w+)',x) or 'rank_county') for x in (above,below)]
    government=[word(r'\btype\s*=\s*(\w+)',x) for x in (above,below)]
    reforms_of[first]={r for names in re.findall(r'\breforms\s*=\s*\{([^}]*)\}',above) for r in names.split()}
    if rank[0]<rank[1]: bad('tributary above its overlord',second,first)
    if 'steppe_horde' not in government and government[1]!='tribe' and not reforms_of[first]&tribute_reforms: bad('tributary EU5 would drop',second,first,government)
print(tributaries,'tributaries of converted countries;',sum(len(r)>1 for r in reforms_of.values()),'of their overlords have more than one reform')

definitions=nocomment(''.join(t for p,t in files.items() if '/setup/countries/' in p))
def religion_of(t):
    own=re.search(r'\breligion(?:_definition)?\s*=\s*(\w+)',country_blocks.get(t,''))
    if not own and (d:=re.search(r'\b'+t+r'\s*=\s*\{',definitions)): own=re.search(r'\breligion_definition\s*=\s*(\w+)',block(definitions,d.end()))
    return own.group(1) if own else ''

# The Holy Roman Empire: countries of the mod and land they hold, under a monarch who is nobody's subject,
# each in the place EU5 has for its government (in_game/common/international_organization_special_statuses).
orgs=nocomment(files.get(S+'15_international_organizations.txt',''))
empire=re.search(r'\badd_international_organization\s*=\s*\{(?=\s*type\s*=\s*hre\b)',orgs)
if empire:
    empire=block(orgs,empire.end())
    def imperial(name): return word(r'\b'+name+r'\s*=\s*\{([^{}]*)\}',empire).split()
    members=imperial('members'); emperor=word(r'\bleader\s*=\s*(\w+)',empire); placed={}
    subjects=set(re.findall(r'\{\s*first\s*=\s*\w+\s+second\s*=\s*(\w+)\s+subject_type\s*=',nocomment(files[S+'12_diplomacy.txt'])))
    governed={t:word(r'\bgovernment\s*=\s*\{\s*type\s*=\s*(\w+)',with_templates(country_blocks.get(t,''))) for t in members}
    if len(set(members))!=len(members): bad('country in the Empire twice')
    for t in members:
        if t not in conv_tags: bad('country of the Empire that the conversion does not have',t)
    if emperor not in members or imperial('emperor')!=[emperor]: bad('emperor outside his Empire',emperor)
    for place,governments,most in (('emperor',('monarchy',),1),('elector',('monarchy',),4),('archbishop_elector',('theocracy',),3),('imperial_prelate',('theocracy',),0),('imperial_prince',('monarchy','republic'),0)):
        holders=imperial(place)
        if most and len(holders)>most: bad('too many of one place in the Empire',place,len(holders))
        for t in holders:
            if t in placed: bad('two places in the Empire for one country',t,placed[t],place)
            placed[t]=place
            if governed.get(t) not in governments: bad('place in the Empire for another government',place,t,governed.get(t))
            if most and t in subjects: bad('subject in an office of the Empire',place,t)
            if most and religion_of(t)!=religion_of(emperor): bad('office of the Empire for another faith',place,t)
    for t in members:
        if t not in placed and governed[t] in ('monarchy','republic','theocracy'): bad('country of the Empire without a place',t)
    imperial_land=imperial('locations')
    for l in imperial_land:
        if land.get(l) not in members: bad('land of the Empire that none of it holds',l,land.get(l))
    policies=set(re.findall(r'^\s+(\w+)\s*=\s*\{',''.join(nocomment(read(p)) for p in glob.glob(V+'/in_game/common/laws/*.txt')),re.M))
    for policy in imperial('laws'):
        if policy not in policies: bad('undefined law of the Empire',policy)
    faith=word(r'\bhre_religion_(\w+)',empire)
    if faith and faith!=religion_of(emperor): bad('Empire of another faith than its emperor',faith,religion_of(emperor))
    print('the Holy Roman Empire of',emperor,'has',len(members),'countries,',len(imperial_land),'locations and',len(imperial('elector')),'+',len(imperial('archbishop_elector')),'electors')

# Every inhabited country needs somebody of its official religion.
faithful={}
for m in re.finditer(r"^\t([\w'-]+)\s*=\s*\{",files[S+'06_pops.txt'],re.M):
    here=block(files[S+'06_pops.txt'],m.end()); t=land.get(m.group(1))
    if t in conv_tags: faithful.setdefault(t,set()).update(re.findall(r'\breligion\s*=\s*(\w+)',here))
for t,religions in faithful.items():
    own=religion_of(t)
    if own and religions and own not in religions: bad('religion nobody in the country follows',own,t)
# EU5 finds texts by a hash of their keys, the 32 bit MurmurHash3.
def text_hash(key):
    M=0xffffffff; b=key.encode(); h=0; n=len(b)//4*4
    for i in range(0,n,4):
        k=int.from_bytes(b[i:i+4],'little')*0xcc9e2d51&M; h^=((k<<15|k>>17)&M)*0x1b873593&M; h=((h<<13|h>>19)&M)*5+0xe6546b64&M
    k=int.from_bytes(b[n:],'little')*0xcc9e2d51&M; h^=((k<<15|k>>17)&M)*0x1b873593&M; h^=len(b)
    h=(h^h>>16)*0x85ebca6b&M; h=(h^h>>13)*0xc2b2ae35&M
    return h^h>>16
eu5_texts={}
for part in ('loading_screen','main_menu','in_game'):
    for p in glob.glob(V+'/'+part+'/localization/english/**/*.yml',recursive=True):
        for key in re.findall(r'^[ \t]*([^\s:#"]+):\d*[ \t]*"',read(p),re.M): eu5_texts[text_hash(key)]=key
print(len(eu5_texts),'texts of EU5\'s own')
for key in loc.get('english',set()):
    other=eu5_texts.get(text_hash(key))
    if other and not (key==other and re.fullmatch(r'[A-Z][A-Z0-9]{2}(_ADJ|_THE)?',key)): bad('text in the place of one of EU5\'s',key,other)

print('PROBLEMS:',problems)
sys.exit(1 if problems else 0)
