"""Vues QA sans limiteur. Arrêt moteur séparé de la fin de la capture CSV."""
import argparse, json, math, re, statistics, subprocess, time
from datetime import datetime
import qa_visual_benchmark as qa

def passes(path):
    lines=path.read_text(encoding="utf-8-sig").splitlines()
    header=[l for l in lines if l.startswith('EVENTS,')][-1].split(',')
    rows=[l.rsplit(',',len(header)-1) for l in lines if l and not l.startswith(('EVENTS,','[HasHeaderRowAtEnd]'))][qa.WARMUP:]
    result={}
    for i,k in enumerate(header):
        if not k.startswith('GPU/') or not ('Lumen' in k or 'ShadowDepths' in k): continue
        v=sorted(float(r[i]) for r in rows if len(r)>i and r[i])
        if len(v)!=qa.FRAMES-qa.WARMUP or not all(math.isfinite(x) and x>=0 for x in v):
            raise ValueError(k)
        result[k]=[round(statistics.median(v),4),v[math.ceil(.95*len(v))-1]]
    return result

def run(label,game):
    folder=qa.ROOT/'Saved/QAVisual'/datetime.now().strftime('facades-'+label+'-%Y%m%d-%H%M%S-%f')
    folder.mkdir(parents=True)
    print(folder,flush=True)
    failed=False
    for view in qa.VIEWS:
        dest=folder/view
        cmd=qa.command(view,dest,False,game=game)
        # 360 images enregistrées sans vsync. Puis laisser le moteur fermer le jeu lui-même.
        cmd[cmd.index('-ExitAfterCsvProfiling')]='-seconds=11'
        cmd.append('-csvNoProcessingThread')
        start=time.time()
        process=subprocess.run(cmd,cwd=game.parent,timeout=210,creationflags=subprocess.CREATE_NO_WINDOW)
        log=dest.with_suffix('.log').read_text(encoding='utf-8-sig',errors='replace')
        report=qa.collect(dest,False,start,game=game)
        gpu=passes(dest.with_suffix('.csv'))
        cfg=report['settings']
        levels=dict(re.findall(r'Applying CVar settings from Section \[(\w+Quality)@(\d+)\]',log))
        hw='2070 SUPER' in report['platform'].get('gpu','')
        ok=not (process.returncode or report['material_messages']) and all((
            hw, len(levels)==11, set(levels.values())=={'2'},
            cfg['r.ScreenPercentage.Default']=='77', cfg['r.AntiAliasingMethod']=='4',
            cfg['r.Lumen.HardwareRayTracing']=='0',cfg['r.Nanite']=='1',
            report['metrics']['GPUTime'] is not None,
            'LogExit: Exiting.' in log, 'VISUEL47 TSR=77.0 GI=2 ombres=2 feuillage=2' in log,
            'M_FaienceCypres' in log, cfg['r.ScreenPercentage']=='77',
            cfg['r.Shadow.Virtual.Enable']=='1',cfg['r.Shadow.Virtual.MaxPhysicalPages']=='2048',
            cfg['r.Lumen.DiffuseIndirect.Allow']=='1',cfg['r.VSync']=='0',cfg['t.MaxFPS']=='0',
            'GPU/ShadowDepths' in gpu, 'GPU/LumenScreenProbeGather' in gpu,
            not re.search(r'page pool overflow|: Error: |Fatal error|RTS_TEST 0',log,re.I),
            report['metrics']['FrameTime']['p95_ms']<16.67))
        report.update(command=cmd,quality_levels=levels,exit_status=process.returncode,passes_ms=gpu,validated=ok)
        dest.with_suffix('.json').write_text(json.dumps(report,indent=2),encoding='utf8')
        print(view,process.returncode,ok,report['metrics']['FrameTime'],len(report['material_messages']),gpu,flush=True)
        failed|=not ok
    return int(failed)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--run',choices=['avant','apres'],required=True)
    p.add_argument('--game',type=qa.Path,default=qa.ROOT/'Saved/Facades51/Windows/RoyaumesDuSeuil/Binaries/Win64/RoyaumesDuSeuil.exe')
    args=p.parse_args()
    exe=args.game.resolve()
    if not exe.is_relative_to((qa.ROOT/'Saved').resolve()) or exe.name!=qa.GAME.name:
        p.error('Choisir un paquet de contrôle sous Saved')
    # Sauvegarder et restaurer uniquement le profil du paquet d'essai.
    ini=exe.parents[2]/'Saved/Config/Windows/GameUserSettings.ini'
    if not ini.resolve().is_relative_to((qa.ROOT/'Saved').resolve()):
        p.error('Profil hors du dossier Saved')
    previous=ini.read_bytes() if ini.exists() else None
    source=qa.GAME.parents[2]/'Saved/Config/Windows/GameUserSettings.ini'
    template=source.read_text(encoding='utf-8-sig')
    profile,count=re.subn(r'(?m)^sg\.(\w+Quality)=[0-9.]+',
        lambda m:'sg.'+m[1]+('=77' if m[1]=='ResolutionQuality' else '=2'),template)
    if count!=12:
        p.error('Profil de qualité incomplet')
    ini.parent.mkdir(parents=True,exist_ok=True)
    try:
        ini.write_text(profile,encoding='utf8')
        raise SystemExit(run(args.run,exe))
    finally:
        if previous is not None:ini.write_bytes(previous)
        else:ini.unlink(missing_ok=True)
