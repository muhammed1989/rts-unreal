from registre import *
from unicodedata import normalize
def norm(s):return normalize('NFD',s.lower()).encode('ascii','ignore')
groupes=['Économie','Armée','Port','Défense','Savoir et culte','Progression','Monument','Merveille','Mécanique','Éclaireurs','Infanterie','Tireurs','Cavalerie','Éléphants','Siège','Marine','Culte','Commandement','Contingents']
alt={'madrasa':'university','mosque':'monastery','prayer-tent':'monastery','lancer':'knight','shaman':'monk','imam':'monk','trade-caravan':'trader'}
seq=collections.defaultdict(list)
for (c,t,k),items in collect.items():
    if (c,k)==('ma','scout'):continue
    b=t=='buildings'
    x=min(items,key=lambda x:x['age'])
    f=famille(k,x,b)
    sites=sorted(set(v for i in items for v in i['producedBy']))
    a,n=normal(c,k,x,f,x['age'],sites)
    generic=alt.get(k,k)
    if f=='Merveille':generic='wonder'
    if f=='Marine':
        for tag,key in [('Archer Ship','galley'),('Incendiary Ship','demolition-ship'),('Springald Ship','hulk'),('Warship','warship')]:
            if tag in x['displayClasses']:generic=key
    if generic not in ref:status='Spécifique'
    elif f=='Merveille':status='Merveille'
    elif ref[generic]!=a:status='Anticipé' if ref[generic]>a else 'Décalé'
    elif x['unique'] or generic!=k and k not in alt:status='Variante'
    else:status='Générique'
    if f=='Monument':status='Transition'
    if f=='Mécanique':status='Règle'
    if 'mercenary-house' in sites or 'foreign-engineering-company' in sites:status='Mercenaire'
    if k.startswith('jeanne-darc'):status='Expérience'
    if k in ('siege-tower','tower-of-the-sultan'):lieu='Troupes sur le terrain'
    elif k=='battering-ram':lieu='Sur le terrain / atelier de siège'
    elif b:lieu=''
    else:lieu=' · '.join(dict.fromkeys('Forum' if v in ('capital-town-center','town-center') else labels.get(v,v) for v in sites))
    if k=='earls-guard':lieu='Caserne'
    if k=='sk-ne-crossbowmen':lieu=labels['archery-range']
    if k=='cheirosiphon' and c=='by':lieu='Sur le terrain / atelier de siège'
    seq[c].append(dict(id=k,type='Bâtiment' if b else 'Unité',famille=f,nom=labels[k],age=a,statut=status,accès=n,origine=lieu,rangs=sorted({i['age'] for i in items}),source='AoE4 World',repère=generic if generic in ref else ''))
for (c,k),(a,f,n) in extras.items():
    seq[c].append(dict(id=k,type='Unité',famille=f,nom=labels[k],age=a,statut='Anticipé' if k=='siege-tower' else 'Spécifique',accès=n,origine='',rangs=[],source='Guide officiel' if k=='pilgrim' else 'Fiche '+roman[a],repère='scout' if k=='vanguard-scout' else k if k=='siege-tower' else ''))
for c,rows in seq.items():
    rows.sort(key=lambda r:(r['age'],r['type'],groupes.index(r['famille']),norm(r['nom'])))
    assert len(set((x['type'],x['id']) for x in rows))==len(rows)
    assert sum(r['famille']=='Merveille' for r in rows)==1,c
    assert {r['age'] for r in rows}=={1,2,3,4}
    peuples[c]['note']=spec[c]
    peuples[c]['entrees']=rows
base=[]
for line,kind in [(builds,'Bâtiment'),(troops,'Unité')]:
    for age,s in enumerate(line,1):
        for k in s.split():
            note=notes.get(k,'')
            if k=='wonder':note='Merveille propre au peuple, selon le mode de victoire.'
            if k=='horseman':note='Accès dès le I chez les Mongols et la Horde d’or.'
            if k=='spearman':note='Disponible au II chez les Anglais.'
            if k=='archer':note='L’arc long anglais et le yumi japonais font partie des remplacements.'
            if k=='stable':note='Accessible au I chez les Mongols et la Horde d’or.'
            if k=='blacksmith':note='La forge japonaise remplit aussi ce rôle dès le I.'
            if k=='monastery':note='Mosquée dès le I à Delhi.'
            if k=='man-at-arms':note='Dès le I chez les Anglais et le II dans le Saint-Empire.'
            if k=='knight':note='Chevalier royal français et chevalier rus’ dès le II.'
            if k=='trade-ship':note='Nécessite un accès à l’eau et une destination commerciale.'
            if k=='warship':note='Les Rus’ et les Maliens font exception dans la fiche IV.'
            if k=='handcannoneer':note='Certaines armées emploient des tireurs propres, dont le janissaire ottoman au III.'
            if k=='bombard':note='Couleuvrine, canon ou grande bombarde selon la civilisation.'
            if k.startswith('stone-wall'):note='Sans équivalent direct chez les Mongols. Accès conditionnel tardif chez les Rus’.'
            base.append(dict(id=k,age=age,type=kind,nom=alias.get(k,labels[k]),accès=note))
assert len(peuples)==len(seq)==25 and set(peuples)==set(seq)
from roles_atlas import assign
jobs=assign(peuples)
data=dict(ages=ages,sources=sources,générique=base,peuples=peuples)
def write():
    (ROOT/'Registre.json').write_text(json.dumps(data,ensure_ascii=False,indent=1),'utf8')
    for kind,file in [('Unité','Unites'),('Bâtiment','Batiments')]:
        with (ROOT/(file+'.csv')).open('w',encoding='utf-8-sig',newline='') as out:
            w=csv.writer(out,delimiter=';')
            w.writerow(['Civilisation','Âge de référence','Catégorie','Nom','Statut','Conditions','Production possible selon progression','Rangs techniques','Clé','Source de l’entrée','Étude 3D du Seuil'])
            for c,d in peuples.items():
                for x in d['entrees']:
                    if x['type']==kind:w.writerow([d['nom'],x['age'],x['famille'],x['nom'],x['statut'],x['accès'],x['origine'],' / '.join(map(str,x['rangs'])),x['id'],x['source'],x.get('modèle','')])
    with (ROOT/'Generique.csv').open('w',encoding='utf-8-sig',newline='') as out:
        w=csv.writer(out,delimiter=';')
        w.writerow(['Âge','Section','Nom','Précision','Page'])
        for x in sorted(base,key=lambda x:x['age']):w.writerow([x['age'],x['type'],x['nom'],x['accès'],sources[x['age']-1]])
    print('Générique',len(base))
    print(collections.Counter((x['type'],x['famille']) for rows in seq.values() for x in rows))
    print(collections.Counter(x['type'] for rows in seq.values() for x in rows))
if __name__=='__main__':write()
