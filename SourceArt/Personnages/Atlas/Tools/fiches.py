from peuples import ROOT
import json
from collections import Counter
import unicodedata
D=json.loads((ROOT/'Registre.json').read_text('utf8'))
P=D['peuples']
ages=D['ages']
S=D['sources']
R=['','I','II','III','IV']
F=[]
def line(s=''):F.append(s)
def names(t):return ' · '.join(x['nom'] for x in t) or '—'
line('# Atlas des quatre âges')
line()
line('[Architecture 3D des 25 peuples](../Architecture/README.md) · [Ouvrir l’atlas après téléchargement](Atlas.html) · [Données génériques](Generique.csv) · [Unités](Unites.csv) · [Bâtiments](Batiments.csv)')
line()
line('## Tronc commun')
line()
line('Les listes présentent les premiers accès, hors campagne. Les rangs successifs sont regroupés. Les fiches ci-dessous précisent les exceptions et les remplacements. Un forum de capitale est normalement présent au départ. En mode Nomade, il doit être construit. Le forum supplémentaire est rangé au II. Les pages I et II mentionnent toutes deux le transport naval, classé ici au I.')
line()
line('| Âge et fiche source | Bâtiments génériques | Unités génériques |')
line('|---|---|---|')
for a in range(1,5):
    rows=[r for r in D['générique'] if r['age']==a]
    line('| ['+R[a]+' · '+ages[a-1]+']('+S[a-1].replace('(','%28').replace(')','%29')+') | '+' | '.join(names(x for x in rows if x['type']==k) for k in ('Bâtiment','Unité'))+' |')
line()
line('## Index des civilisations')
line()
codes=sorted(P,key=lambda k:unicodedata.normalize('NFD',P[k]['nom']).encode('ascii','ignore'))
line(' · '.join('['+P[k]['nom']+'](#fiche-'+k+')' for k in codes))
line()
line('Les monuments sont associés à l’âge atteint. Les choix de monument, de dynastie, de contrat et de commanderie sont parfois exclusifs. Les formes de Jeanne relèvent de l’expérience. Le décompte comprend les variantes de recrutement et les contingents. Le tableau des constructions sépare les règles de collecte et de gravure des bâtiments.')
line()
line('[Répertoire officiel des civilisations]('+S[4]+') · [Données publiques et localisation d’AoE4 World]('+S[5]+') · [Méthode](README.md)')
for c in codes:
    d=P[c]
    line()
    line('<a id="fiche-'+c+'"></a>')
    line()
    line('## '+d['nom'])
    line()
    line(d['note'])
    line()
    line('| Âge | Constructions et progression | Unités |')
    line('|---|---|---|')
    for a in range(1,5):
        rows=[r for r in d['entrees'] if r['age']==a]
        def cell(k):
            groups={}
            for r in rows:
                if r['type']==k:groups.setdefault(r['famille'],[]).append(r)
            return '<br>'.join('**'+name+'** — '+names(items) for name,items in groups.items()) or '—'
        line('| '+R[a]+' | '+cell('Bâtiment')+' | '+cell('Unité')+' |')
    line()
    for x in d['entrees']:
        if x['accès'] and x['id'] not in ('capital-town-center','town-center','transport-ship','war-junk') and x['famille']!='Monument':
            line('- '+R[x['age']]+' · **'+x['nom']+'** — '+x['accès'])
    line()
    line('[Retour à l’index](#index-des-civilisations)')
(ROOT/'Fiches.md').write_text('\n'.join(F)+'\n','utf8')
print('Fiches',len(codes),'Bâtiments par âge',Counter(x['age'] for x in D['générique'] if x['type']=='Bâtiment'))
