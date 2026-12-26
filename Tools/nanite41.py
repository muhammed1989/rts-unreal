"""Unreal 5.9, après les imports. Activer uniquement la permutation Nanite des 31 matériaux U41."""
import unreal as ue

def cibles():
    for modele, noms in {
        'Barracks': 'Paving Stone Paint CopperPaint Copper Brick Timber Tile Leaves',
        'House': 'Paving Brick Timber Paint Steel CopperPaint Tile Leaves',
        'Keep': 'Paving Stone Paint CopperPaint Steel Copper Timber Slate Brick Leaves Ornement',
    }.items():
        for nom in noms.split():
            yield f'/Game/SeuilU2/Modeles/{modele}/{modele}/Materials/{modele}_{nom}'
    yield '/Game/SeuilU2/Civils/Sipahi/Materials/Sipahi_Pigments'
    yield '/Game/SeuilU2/Atelier/Parvis/Materials/Parvis_Ornement'
    yield '/Game/SeuilU2/M_Relief'

def main():
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    lib = ue.MaterialEditingLibrary
    usage = ue.MaterialUsage.MATUSAGE_NANITE
    paths = list(cibles())
    assert len(set(paths)) == len(paths) == 31
    materials = [assets.load_asset(p) for p in paths]
    for path, mat in zip(paths, materials):
        if not isinstance(mat, (ue.Material, ue.MaterialInstanceConstant)) or mat.get_path_name().split('.')[0] != path:
            raise RuntimeError(f'Matériau invalide {path}')
    changed = 0
    for path, mat in zip(paths, materials):
        if not lib.has_material_usage(mat, usage):
            if isinstance(mat, ue.MaterialInstanceConstant):
                lib.set_material_usage_override(mat, usage, True, True)
            else:
                lib.set_base_material_usage(mat, usage, True)
            if not lib.has_material_usage(mat, usage) or not assets.save_loaded_asset(mat, False):
                raise RuntimeError(f'Échec activation Nanite {path}')
            changed += 1
        ue.log(f'NANITE41 OK {path}')
    ue.log(f'NANITE41 total={len(paths)} changed={changed}')

if __name__ == '__main__':
    main()
