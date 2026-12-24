import unreal as u

base = '/Game/SeuilU2'
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
if not assets.does_asset_exist(base+'/M_Relief'):
    m = u.AssetToolsHelpers.get_asset_tools().create_asset('M_Relief',base,u.Material,u.MaterialFactoryNew())
    lib = u.MaterialEditingLibrary
    v = lib.create_material_expression(m,u.MaterialExpressionVertexColor,-350,0)
    lib.connect_material_property(v,'',u.MaterialProperty.MP_BASE_COLOR)
    m.set_editor_property('two_sided',True)
    lib.recompile_material(m)
    assets.save_loaded_asset(m)
if not assets.does_asset_exist(base+'/Frontiere'):
    level = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert level.new_level(base+'/Frontiere')
    u.get_editor_subsystem(u.EditorActorSubsystem).spawn_actor_from_class(u.PlayerStart,u.Vector(0,0,500))
    assert level.save_current_level()
u.log("VALLEE_OK")