"""Contrôle du paquet isolé, sans toucher aux réglages de l'installation."""
from pathlib import Path
import argparse
import json
import re
import subprocess
import time
import qa_visual_benchmark as qa
from mesurerFacades51 import passes

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--lot53', action='store_true', help='Mesurer le paquet isolé sous Saved/Controle1453/Lot53')
args = parser.parse_args() if __name__ == '__main__' else parser.parse_args([])
out = qa.ROOT / 'Saved/Controle1453'
if args.lot53:
    out = out / 'Lot53'
game = out / 'Windows/RoyaumesDuSeuil/Binaries/Win64/RoyaumesDuSeuil.exe'
ini = game.parents[2] / 'Saved/Config/Windows/GameUserSettings.ini'


def capture(folder, view, flags=None):
    dest = folder / view
    bench = flags is None
    cmd = qa.command(view if bench else 'Halage50', dest, False, not bench, game)
    if bench:
        cmd.append('-csvNoProcessingThread')
        cmd[cmd.index('-ExitAfterCsvProfiling')] = '-seconds=13'
    else:
        cmd.remove('-SansHUD')
        cmd.remove('-VueHalage50')
        cmd.extend(flags)
    started = time.time()
    p = subprocess.run(cmd, cwd=game.parent, timeout=160, creationflags=subprocess.CREATE_NO_WINDOW)
    log = dest.with_suffix('.log').read_text(encoding='utf-8-sig',errors='replace')
    errors = re.findall(r'^.*(?:LogMaterial\w*:\s*(?:Warning|Error)|: Error: |Fatal error|RTS_TEST 0|page pool overflow).*$',
                        log, re.I | re.M)
    valid = not errors and p.returncode == 0 and 'LogExit: Exiting.' in log
    d = dict(command=cmd, exit_status=p.returncode, errors=errors)
    if bench:
        report = qa.collect(dest, False, started, game=game)
        gpu = passes(dest.with_suffix('.csv'))
        d.update(report, passes_ms=gpu)
        settings = report['settings']
        levels = dict(re.findall(r'Applying CVar settings from Section \[(\w+Quality)@(\d+)\]',log))
        d['quality'] = levels
        valid = valid and len(levels)==11 and set(levels.values())=={'2'} and all(
            settings[k]==v for k,v in [('r.ScreenPercentage','77'),('r.ScreenPercentage.Default','77'),
            ('r.Shadow.Virtual.Enable','1'),('r.Lumen.DiffuseIndirect.Allow','1'),('r.VSync','0'),('t.MaxFPS','0')])
        valid = valid and '2070 SUPER' in d['platform']['gpu'] and 'GPU/ShadowDepths' in gpu and 'GPU/LumenScreenProbeGather' in gpu
        d['budget'] = d['metrics']['FrameTime']['p95_ms'] < 16.67
    else:
        valid = valid and 'RTS_TEST 1 civ=0 map=3' in log and dest.with_suffix('.png').is_file()
    d['valid'] = valid
    dest.with_suffix('.json').write_text(json.dumps(d,indent=2),encoding='utf8')
    print(folder.name, view, valid, p.returncode, d.get('metrics',{}).get('FrameTime'),len(errors),flush=True)
    return valid and d.get('budget',True)


def main():
    source = qa.GAME.parents[2]/'Saved/Config/Windows/GameUserSettings.ini'
    config,n = re.subn(r'(?m)^sg\.(\w+Quality)=[0-9.]+',
        lambda m:'sg.'+m[1]+('=77' if m[1]=='ResolutionQuality' else '=2'),
        source.read_text(encoding='utf-8-sig'))
    if n!=12 or not ini.resolve().is_relative_to(out.resolve()):
        raise RuntimeError('Profil isolé invalide')
    backup = ini.read_bytes() if ini.exists() else None
    ini.parent.mkdir(parents=True,exist_ok=True)
    ok = True
    try:
        ini.write_text(config,encoding='utf8')
        for i in range(1,4):
            folder = out / f'Serie{i}'
            folder.mkdir()
            for view in ('Proche','Large','Halage50'):
                ok &= capture(folder,view)
        if args.lot53:
            return int(not ok)
        for name in ('VueHalage50','Tours18','Bombarde','Ouverture','Vigie'):
            ok &= capture(out,name,['-'+name])
    finally:
        if backup is not None:
            ini.write_bytes(backup)
        else:
            ini.unlink(missing_ok=True)
    return int(not ok)


if __name__ == '__main__':
    raise SystemExit(main())
