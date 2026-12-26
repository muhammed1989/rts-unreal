"""Transposition libre en rôles d’atelier, sans statistiques, graphismes ou animations du jeu de référence."""
from peuples import *
def design(c,row):
    k=row['id']
    f=row['famille']
    if k=='pilgrim':return 'civ','livre','marchand'
    if row['type']!='Unité' or k in ('cattle','highland-cattle','worker-elephant'):return
    if f=='Marine':
        w='harpon' if 'fishing' in k else 'corde' if 'trade' in k else 'rame' if 'transport' in k else 'torche' if any(t in k for t in ('explosive','demolition')) else 'longuevue' if row['age']>=3 else 'arc'
        return 'mer',w,'marin'
    if f=='Siège':
        w='maillet' if 'ram' in k or 'tower' in k else 'treuil' if k in ('springald','mangonel','bed-crossbow','manjaniq') or 'trebuchet' in k else 'boulet' if 'bombard' in k else 'ecouvillon'
        return 'siege',w,'artisan'
    if f=='Contingents' and not k.endswith('levy'):return 'inf','banniere','garde'
    if f=='Éléphants':return 'inf','harpon','garde'
    if f=='Économie' and k!='mounted-villager':
        return ('civ','faucille','paysan') if k.endswith('villager') else ('civ','livre','marchand')
    if f=='Culte' and 'warrior' not in k:return 'foi','crosse' if k in ('prelate','monk','volur','shaman','shinto-priest') else 'livre','prelat' if k=='prelate' else 'religieux'
    if k=='jeanne-darc-peasant':return 'civ','panier','femme'
    if f in ('Cavalerie','Éclaireurs') or ('mounted' in k or 'cavalry' in k or 'warrior-monk' in k or k in ('khan','batu-khan','king','lord-of-lancaster','jeanne-darc-knight','jeanne-darc-markswoman')):
        if f=='Éclaireurs':return 'cav','lame','pisteur'
        if k in ('khan','batu-khan','king','lord-of-lancaster','uma-bannerman'):return 'cav','banniere','chef'
        if k=='mehter':return 'cav','tambour','musicien'
        if k in ('black-rider','jeanne-darc-markswoman'):return 'cav','fusil','lourd'
        if any(s in k for s in ('archer','mangudai','hunter','akinji','onna-musha','genitour','raider','mohe')):return 'cav','arc','archer'
        if k.endswith('knight') or k in ('cataphract','templar-brother','iron-pagoda','chevalier-confrere','imperial-guard','torguud'):return 'cav','lance','noble'
        if 'warrior-monk' in k:return 'cav','crosse','garde'
        if 'lancer' in k or 'yari' in k or 'horseman' in k:return 'cav','pique','garde'
        return 'cav','sabre','lourd' if row['age']>=3 else 'leger'
    if 'bannerman' in k or k=='daimyo':return 'inf','banniere','chef'
    if f=='Tireurs' or k in ('jeanne-darc-hunter','jeanne-darc-blast-cannon') or 'ashigaru' in k:
        if 'grenadier' in k:return 'tir','bombe','garde'
        if any(t in k for t in ('crossbow','arbaletrier','zhuge-nu')):return 'tir','arbalete','pavois'
        if k in ('javelin-thrower','mansa-javelineer','bedouin-skirmisher','shield-maiden'):return 'tir','pique','leger'
        if any(t in k for t in ('archer','yumi','bogmadr','longbow','yeoman','wynguard','hunter')):return 'tir','long' if 'longbow' in k or 'yumi' in k else 'arc','archer'
        return 'tir','fusil','janissaire' if k=='janissary' else 'fusilier'
    if 'spearman' in k or k in ('donso','limitanei','pikeman','bondi','kharash'):return 'inf','pique','lourd' if k=='heavy-spearman' else 'leger'
    if k in ('earls-guard','atgeirmadr','militia-halberdier','onna-bugeisha') or 'naginata' in k:return 'inf','hallebarde','garde'
    if k in ('varangian-guard','berserker','cateran','freeborn-warrior','gallowglass'):return 'inf','hache','lourd' if row['age']>=3 else 'leger'
    if 'landsknecht' in k or 'zhanma' in k:return 'inf','espadon','plume'
    if k in ('kanabo-samurai','man-at-arms','gilded-man-at-arms','ghulam','amir-warrior'):return 'inf','masse','lourd'
    if k in ('samurai','shinobi','palace-guard','khaganate-palace-guard'):return 'inf','sabre','garde'
    return 'inf','epee','lourd' if row['age']>2 else 'garde'
def assign(D):
    jobs={}
    for c,d in D.items():
        for r in d['entrees']:
            role=design(c,r)
            if role is None:continue
            kind,w,cut=role
            # Mutualiser les doublons d’équipement, y compris les équipages et les renforts.
            keys=[]
            for a in sorted(set([r['age']]+[x for x in r['rangs'] if x>r['age'] and len(r['rangs'])>1])):
                female=r['id'].startswith('jeanne-darc-') or 'musofadi' in r['id'] or r['id'] in ('volur','shield-maiden','onna-musha','onna-bugeisha')
                suffix='_dame' if female and cut!='femme' else ''
                key=f"{c.upper()}_{kind}_{w}_{cut}{suffix}_A{a}"
                keys.append(key)
                jobs.setdefault(key,(c,a,w,kind,cut))
            r['modèle']=keys[0]
            r['études']=keys
    return jobs
