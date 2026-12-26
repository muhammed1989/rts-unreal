"""UE 5.9. Instances signalées dans CoteGalata.log. Aucun changement de graphe ou de maillage."""
import unreal as ue


def cibles():
    for groupe, noms, finitions in [
        ('Arsenal', 'ChantierNaval GalereAmirale', 'Ornement'),
        ('Ateliers', 'Entrepot Mercier Teinturerie', 'Ornement Patine'),
        ('Mahalle', 'Cesme', 'Ornement'),
        ('Mahalle', 'Han Konak Lokanta Yali', 'Ornement Patine'),
        ('Modeles/Cannon', 'Cannon', 'CopperPaint Paint'),
        ('Port', 'Bains Bastion Courtine Etal Felouque Fret Ponton Quai Seuil', 'Ornement'),
        ('Port', 'MaisonBleue MaisonOcre MaisonRose MaisonSaule', 'Ornement Tuiles'),
    ]:
        for nom in noms.split():
            for finition in finitions.split():
                yield f'/Game/SeuilU2/{groupe}/{nom}/Materials/{nom}_{finition}'


def main():
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    lib = ue.MaterialEditingLibrary
    usage = ue.MaterialUsage.MATUSAGE_NANITE
    paths = list(cibles())
    assert len(set(paths)) == len(paths) == 36
    materials = [(path, assets.load_asset(path)) for path in paths]
    for path, mat in materials:
        if not isinstance(mat, ue.MaterialInstanceConstant) or mat.get_path_name().split('.')[0] != path:
            raise RuntimeError(f'Instance invalide {path}')
    changed = 0
    for path, mat in materials:
        if not lib.has_material_usage(mat, usage):
            lib.set_material_usage_override(mat, usage, True, True)
            if not lib.has_material_usage(mat, usage) or not assets.save_loaded_asset(mat, False):
                raise RuntimeError(f'Échec activation Nanite {path}')
            changed += 1
        ue.log(f'NANITE51 OK {path}')
    ue.log(f'NANITE51 total={len(paths)} changed={changed}')


if __name__ == '__main__':
    main()
