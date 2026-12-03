"""Rebuild the generated Basen Siedem level with Unreal's editor Python plugin."""
import math
import os
import sys
from pathlib import Path
import unreal as ue

ROOT = "/Game/Port"
MAP = ROOT + "/L_Quayside"
SIGN_FONT = ROOT + "/F_PortSigns"
MISSION_MARKER_BLUEPRINT = ROOT + "/BP_GroblaMissionMarker"
POLISH_GLYPHS = "ĄĆĘŁŃÓŚŹŻąćęłńóśźż"
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
assets = ue.EditorAssetLibrary
palette = {
    "umber": "9e6852", "skin": "ce9f7d", "wine": "88384b", "slate": "536776", "haze": "8798a0",
    "tiles": "e1c8a4", "paper": "efe1be", "signal": "ff715a",
    "sea": "285e68", "foam": "80aaa2", "quay": "c0ae8c", "road": "595f60",
    "paint": "f5dea2", "steel": "354b52", "glass": "598e99", "ivory": "f2dfb6",
    "brick": "b45b43", "rust": "924936", "green": "3f7974", "navy": "2c4752",
    "lane": "414c50", "concrete": "858682", "yellow": "f0ad42", "red": "c84336", "rubber": "31373b",
}
materials = {}
shapes = {}

def make_mission_marker_blueprint():
    if assets.does_asset_exist(MISSION_MARKER_BLUEPRINT):
        return assets.load_asset(MISSION_MARKER_BLUEPRINT)

    parent = ue.load_class(None, "/Script/GrandTheftAgent.PortMissionInstance")
    assert parent, "native mission marker class"
    factory = ue.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    blueprint = asset_tools.create_asset("BP_GroblaMissionMarker", ROOT, ue.Blueprint, factory)
    assert blueprint and assets.save_loaded_asset(blueprint, only_if_is_dirty=False)
    return blueprint

def make_grobla_objectives(marker_blueprint):
    world = ue.EditorLoadingAndSavingUtils.new_blank_map(False)
    from grobla import build_objective_sites
    build_objective_sites(mesh, word)
    generated_class = marker_blueprint.generated_class()
    assert generated_class, MISSION_MARKER_BLUEPRINT
    objectives = (
        ("Appeals window marker", "Grobla.Window", 11200, 10210),
        ("Basia doorstep marker", "Grobla.Door", 4100, 14590),
    )
    instance_ids = set()
    for label, objective_id, x, y in objectives:
        marker = actors.spawn_actor_from_class(generated_class, point(x, y, 190), ue.Rotator())
        assert marker, label
        marker.set_actor_label(label)
        marker.set_editor_property("instance_id", ue.Name(objective_id))
        marker.set_actor_scale3d(ue.Vector(.18, .18, .65))
        instance_ids.add(str(marker.get_editor_property("instance_id")))
    assert instance_ids == {"Grobla.Window", "Grobla.Door"}
    assert ue.EditorLoadingAndSavingUtils.save_map(world, ROOT + "/L_GroblaObjectives")

def make_sign_font():
    if assets.does_asset_exist(SIGN_FONT):
        return assets.load_asset(SIGN_FONT)
    # TextRender needs an offline atlas. The engine's default atlas lacks Polish letters.
    engine_content = ue.Paths.convert_relative_path_to_full(ue.Paths.engine_content_dir())
    source = Path(engine_content) / "Slate/Fonts/Roboto-Bold.ttf"
    if sys.platform == "darwin":
        # UE's Mac offline font importer looks up a PostScript name through Core Text.
        import ctypes
        cf = ctypes.CDLL("/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation")
        core_text = ctypes.CDLL("/System/Library/Frameworks/CoreText.framework/CoreText")
        cf.CFURLCreateFromFileSystemRepresentation.restype = ctypes.c_void_p
        filename = os.fsencode(source)
        url = ctypes.c_void_p(cf.CFURLCreateFromFileSystemRepresentation(None, filename, len(filename), False))
        core_text.CTFontManagerRegisterFontsForURL(url, 1, None)  # This editor process only.
        cf.CFRelease(url)
        face = "Roboto-Bold"
    elif sys.platform == "win32":
        import ctypes
        assert ctypes.windll.gdi32.AddFontResourceExW(str(source), 0x10, None)  # FR_PRIVATE
        face = "Roboto"
    else:
        face = str(source)  # UE's Linux importer takes a file path.
    factory = ue.TrueTypeFontFactory()
    options = factory.get_editor_property("import_options")
    data = options.get_editor_property("data")
    settings = {
        "font_name": face, "enable_bold": True, "height": 28,
        "chars": "".join(chr(c) for c in range(32, 127)) + POLISH_GLYPHS, "include_ascii_range": False,
        "use_distance_field_alpha": True, "distance_field_scale_factor": 4,
        "texture_page_width": 512, "texture_page_max_height": 512,
    }
    for key, value in settings.items():
        data.set_editor_property(key, value)
    options.set_editor_property("data", data)
    font = asset_tools.create_asset("F_PortSigns", ROOT, ue.Font, factory)
    assert font and assets.save_loaded_asset(font, only_if_is_dirty=False)
    return font

def point(x, y, z):
    return ue.Vector(float(x), float(y), float(z))

def mesh(label, x, y, z, length, width, height, color, solid=False, yaw=0, shape="Cube"):
    # Dimensions are in centimetres. The position is at the centre of the base.
    actor = actors.spawn_actor_from_class(ue.StaticMeshActor, point(x, y, z + height / 2),
                                           ue.Rotator(yaw=yaw))
    actor.set_actor_label(label)
    comp = actor.static_mesh_component
    comp.set_static_mesh(shapes[shape])
    comp.set_material(0, materials[color])
    comp.set_collision_profile_name("BlockAll" if solid else "NoCollision")
    actor.set_actor_scale3d(point(length / 100, width / 100, height / 100))
    return actor

def word(key, x, y, z, size, yaw=180, *, invariant=False, table="Port.Signs"):
    actor = actors.spawn_actor_from_class(ue.TextRenderActor, point(x, y, z), ue.Rotator(yaw=yaw))
    actor.set_actor_label(key)
    comp = actor.get_component_by_class(ue.TextRenderComponent)
    comp.set_font(sign_font)
    text = (ue.TextLibrary.make_invariant_text(key) if invariant
            else ue.TextLibrary.text_from_string_table(table, key))
    comp.set_text(text)
    comp.set_world_size(size)
    comp.set_horizontal_alignment(ue.HorizTextAligment.EHTA_CENTER)
    comp.set_text_render_color(ue.Color(r=255, g=230, b=171, a=255))
    return actor

def warehouse(x, y, length, width, height, color, number):
    mesh("Warehouse " + number, x, y, 0, length, width, height, color, True)
    mesh("Standing seam roof", x, y, height, length + 40, width + 40, 35, "steel")
    for dx in range(-int(length / 2) + 110, int(length / 2), 280):
        mesh("Roof seam", x + dx, y, height + 35, 14, width, 9, "glass")
    for dy in (-width * .27, width * .27):
        mesh("Loading door", x - length / 2 - 7, y + dy, 0, 12, 340, height * .64, "navy")
    word(number, x - length / 2 - 18, y, height * .80, 145, invariant=True)

def container(x, y, color, z=0):
    mesh("Cargo container", x, y, z, 580, 248, 255, color, True)
    for dx in range(-235, 260, 62):
        mesh("Container rib", x + dx, y, z + 254, 10, 235, 5, "steel")

def lamp(x, y):
    mesh("Lamp post", x, y, 0, 22, 22, 430, "steel", True)
    mesh("Lamp bracket", x, y - 45, 416, 28, 110, 17, "steel")
    mesh("Lamp lens", x, y - 94, 402, 45, 52, 14, "ivory")

def crane(x, y):
    for dx in (-185, 185):
        for dy in (-140, 140):
            mesh("Crane leg", x + dx, y + dy, 0, 60, 60, 770, "yellow", True)
    mesh("Crane bridge", x, y, 760, 500, 372, 112, "yellow")
    mesh("Crane jib", x, y - 400, 885, 94, 1200, 80, "yellow")
    mesh("Hook cable", x, y - 940, 545, 9, 9, 340, "steel")
    mesh("Operator cab", x + 120, y, 872, 190, 185, 145, "glass")

def lane(points, width, stripe, z):
    for (x, y), (x2, y2) in zip(points, points[1:]):
        dx, dy = x2-x, y2-y
        length = math.hypot(dx, dy)
        yaw = math.degrees(math.atan2(dy, dx))
        mesh("Driving lane", (x+x2)/2, (y+y2)/2, z, length+45, width, 1, "lane", yaw=yaw)
        for travel in range(175, int(length)-60, 490):
            mesh("Route paint", x+dx*travel/length, y+dy*travel/length, z+2,
                 145, 18, 1, stripe, yaw=yaw)
        # Rounded junction so the pavement remains continuous at bends.
        mesh("Junction", x2, y2, z-.4, width, width, 1, "lane", shape="Cylinder")

def sign(key, x, y, width, color):
    for dy in (-width*.39, width*.39):
        mesh("Sign post", x, y+dy, 0, 20, 20, 220, "steel")
    mesh("Direction board", x, y, 150, 25, width, 140, color)
    word(key, x-16, y, 169, 82)

def garage():
    for x in (-821, 151):
        mesh("Workshop side wall", x, 1270, 5, 37, 920, 323, "green", True)
    mesh("Workshop rear wall", -335, 1705, 5, 1000, 40, 323, "green", True)
    mesh("Workshop roof", -335, 1252, 330, 1060, 968, 42, "navy")
    mesh("Workshop sign fascia", -335, 812, 293, 1010, 55, 116, "navy")
    word("Garage.Shop", -335, 779, 308, 81, -90)
    for x in (-799, 129):
        mesh("Workshop door frame", x, 836, 5, 39, 68, 294, "yellow", True)
    shutter = mesh("Warsztat Lis shutter", -335, 840, 6, 892, 34, 287, "slate", True)
    shutter.static_mesh_component.set_mobility(ue.ComponentMobility.MOVABLE)
    shutter.tags = [ue.Name("PortShutter")]
    panel = mesh("Concession lock panel", -330, 811, 112, 415, 14, 108, "navy")
    stripe = mesh("Lock light", -330, 799, 216, 414, 9, 8, "pinklit")
    line1 = word("Garage.Meridian", -330, 798, 175, 30, -90)
    line2 = word("Garage.Lien", -330, 798, 126, 35, -90)
    for part in (panel, stripe, line1, line2):
        part.root_component.set_mobility(ue.ComponentMobility.MOVABLE)
        keep = ue.AttachmentRule.KEEP_WORLD
        part.attach_to_actor(shutter, "", keep, keep, keep, False)

    mesh("Mechanic's bench", -638, 1440, 10, 290, 95, 98, "rust", True)
    mesh("Bench top", -638, 1440, 108, 310, 110, 12, "tiles")
    for x in (-371, -295, -219):
        for z in (8, 39, 70):
            mesh("Workshop tire", x, 1550, z, 69, 69, 29, "rubber", shape="Cylinder")
    mesh("Workshop tool cabinet", 41, 1430, 7, 136, 88, 130, "red", True)
    for z in (40, 70, 100):
        mesh("Drawer handle", 41, 1383, z, 98, 4, 4, "ivory")
    mesh("Work light", -335, 828, 407, 260, 28, 12, "ivory")
    for x in (-785, 105):
        mesh("Garage parking lines", x, 525, 13, 14, 530, 2, "yellow")


def payroll_office():
    mesh("Hala 03 window", 7090, 2, 150, 560, 16, 106, "glass")
    for x in (6880, 7020, 7160, 7300):
        mesh("Window mullion", x, 13, 150, 12, 12, 109, "navy")
    mesh("Payroll sign fascia", 7080, 18, 270, 790, 26, 107, "navy")
    word("Warehouse.Payroll", 7080, 35, 285, 72, 90)
    mesh("Payroll desk top", 7100, 103, 99, 194, 70, 9, "tiles", True)
    for x in (7018, 7182):
        mesh("Desk trestle", x, 103, 7, 12, 63, 91, "green", True)
    for x in (7040, 7070, 7115):
        mesh("Timesheet", x, 105, 109, 23, 35, 1, "paper", yaw=x % 17)
    mesh("Desk lamp", 7170, 95, 109, 13, 13, 37, "steel")
    mesh("Desk light", 7165, 95, 144, 28, 22, 7, "yellow")


def radio_truck():
    x, y = 9280, -2720
    mesh("Radio Rysa outside broadcast van", x, y, 50, 520, 194, 165, "wine", True)
    mesh("Radio studio roof", x, y, 215, 535, 202, 15, "paper")
    mesh("Studio stripe", x, y-98, 83, 515, 4, 12, "paper")
    mesh("Radio cab glass", x+182, y-99, 139, 85, 6, 54, "glass")
    word("Radio.Van", x-53, y-102, 117, 41, -90)
    for dx in (-167, 162):
        for dy in (-100, 100):
            wheel = mesh("Radio van tire", x+dx, y+dy, 7, 72, 72, 26, "rubber", shape="Cylinder")
            wheel.set_actor_location(point(x+dx, y+dy, 44), False, False)
            wheel.set_actor_rotation(ue.Rotator(roll=90), False)
    mesh("Radio mast", x-146, y, 230, 14, 14, 320, "ivory")
    for z, span in ((470, 160), (510, 110), (545, 70)):
        mesh("Transmitter aerial", x-146, y, z, span, 10, 7, "steel")
    mesh("On air housing", x+32, y, 232, 224, 52, 70, "navy")
    live = word("Radio.OnAir", x+32, y-30, 244, 33, -90)
    live.root_component.set_mobility(ue.ComponentMobility.MOVABLE)
    live.tags = [ue.Name("PortOnAir")]


def city():
    sky = mesh("Evening sky", 6500, 0, -50000, 100000, 100000, 100000, "sky", shape="Sphere")
    sky.static_mesh_component.set_cast_shadow(False)
    for row in range(2):
        for i in range(28):
            x = -9000 + i * 1170
            y = (-11500 if row else 21500) + i * 391 % 2900
            h = 1100 + (i*367 + row*493) % 2550
            width = 450 + (i*182) % 620
            mesh("Harbour skyline", x, y, -140, width, 850, h, "haze" if i%3 else "slate")
            if i%3 == 0:
                mesh("Water tower", x+80, y, h-142, 175, 175, 198, "steel", shape="Cylinder")
            for z in range(215, int(h)-220, 350):
                mesh("Distant window strip", x, y+(-425 if row==0 else 425), z,
                     width*.71, 8, 54, "amberlit" if i%4==0 else "cyanlit")
    for i in range(10):
        mesh("Far quay elevator", 24000 + i%3*870, -7000+i*1490, -140,
             1150, 940, 880+i*371%1600, "haze")


def import_portraits():
    source = Path(__file__).resolve().parents[1] / "Art" / "T_DockPortraits.jpg"
    task = ue.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", ROOT)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = assets.load_asset(ROOT + "/T_DockPortraits")
    assert texture, source
    texture.set_editor_property("lod_group", ue.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_EDITOR_ICON)
    assert assets.save_loaded_asset(texture, only_if_is_dirty=False)


def make_sky_material():
    name = "M_PortSky"
    path = ROOT + "/" + name
    mat = assets.load_asset(path) if assets.does_asset_exist(path) else asset_tools.create_asset(
        name, ROOT, ue.Material, ue.MaterialFactoryNew())
    edit = ue.MaterialEditingLibrary
    edit.delete_all_material_expressions(mat)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    def node(cls):
        return edit.create_material_expression(mat, cls)
    def rgb(r, g, b):
        n = node(ue.MaterialExpressionConstant3Vector)
        n.constant = ue.LinearColor(r, g, b, 1)
        return n
    uv = node(ue.MaterialExpressionTextureCoordinate)
    channel = node(ue.MaterialExpressionComponentMask)
    channel.set_editor_property("g", True)
    edit.connect_material_expressions(uv, "", channel, "")
    gradient = node(ue.MaterialExpressionLinearInterpolate)
    edit.connect_material_expressions(rgb(.012, .023, .074), "", gradient, "A")
    edit.connect_material_expressions(rgb(.28, .115, .29), "", gradient, "B")
    edit.connect_material_expressions(channel, "", gradient, "Alpha")
    edit.connect_material_property(gradient, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat)
    assert assets.save_loaded_asset(mat, only_if_is_dirty=False)
    return mat


def luminous_material(name, rgb):
    path = ROOT + "/M_" + name
    mat = assets.load_asset(path) if assets.does_asset_exist(path) else asset_tools.create_asset(
        "M_" + name, ROOT, ue.Material, ue.MaterialFactoryNew())
    edit = ue.MaterialEditingLibrary
    edit.delete_all_material_expressions(mat)
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    c = edit.create_material_expression(mat, ue.MaterialExpressionConstant3Vector)
    c.constant = ue.LinearColor(*rgb, 1)
    edit.connect_material_property(c, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat)
    assert assets.save_loaded_asset(mat, only_if_is_dirty=False)
    return mat


def make_port():
    mesh("Open water", 6500, 0, -180, 110000, 110000, 45, "sea")
    for i in range(50):
        mesh("Wake", -6000 + (i * 733) % 31000, -6900 - (i * 421) % 10400,
             -133, 100 + (i * 67) % 650, 16, 3, "foam", yaw=7)
    mesh("Quay", 6150, 0, -140, 15800, 11500, 140, "quay")
    mesh("Marshalling yard", 5900, 0, 0, 15100, 10600, 5, "road")
    for x in range(-1300, 13800, 640):
        mesh("Paving joint", x, 0, 5, 6, 10520, .5, "concrete")
    for y in range(-4870, 5110, 670):
        mesh("Paving joint", 5900, y, 5, 14900, 5, .5, "concrete")
    lane([(-1150,0),(280,0),(1580,2080),(5310,2080),(6750,760),
          (8950,760),(11680,0),(13050,0)], 810, "yellow", 7)
    lane([(280,0),(1600,-3480),(9050,-3480),(11680,0)], 1090, "foam", 10)
    sign("Quay.Waterfront", 1350, -2010, 700, "green")
    sign("Quay.Warehouses", 1350, 1300, 670, "rust")
    garage()
    city()
    # A continuous open waterfront and a shorter S-shaped route between sheds.
    warehouse(3990, -100, 3080, 2910, 455, "brick", "01")
    warehouse(7630, 3200, 2480, 3050, 420, "green", "02")
    warehouse(7660, -1140, 2630, 2270, 500, "brick", "03")
    for x in range(700, 10600, 730):
        mesh("Quayside kerb", x, -4120, 6, 430, 52, 18, "ivory")
    for x in range(-1100, 13700, 450):
        mesh("Quay coping", x, -5550, 0, 415, 75, 38, "ivory")
    for x in (-800, 1400, 4000, 6100, 8400, 10600, 13100):
        mesh("Bollard", x, -5380, 0, 85, 85, 105, "steel", True, shape="Cylinder")
    for x in (3500, 7000, 10200):
        crane(x, -4990)
    for x in (2700, 3380, 4060, 9900, 10580):
        container(x, 4760, "red")
        container(x, 4485, "green")
    container(3380, 4760, "navy", 255)
    for x in (-500, 2400, 5780, 9280, 13300):
        lamp(x, 5150)
    payroll_office()
    radio_truck()
    mesh("Korda's sedan", 12000, 1120, 27, 445, 178, 78, "navy", True)
    mesh("Sedan cabin", 11980, 1120, 104, 220, 151, 59, "glass")
    for dx in (-142, 142):
        for dy in (-85, 85):
            mesh("Sedan wheel", 12000+dx, 1120+dy, 6, 62, 24, 62, "rubber", shape="Sphere")
    for i in range(7):
        mesh("Ramp crossing", 11740, -350 + i * 120, 14, 440, 60, 3, "paint")
    for y in (-690, 690):
        mesh("Ferry gate", 11500, y, 0, 92, 92, 750, "yellow", True)
    mesh("Ferry gate lintel", 11500, 0, 750, 105, 1472, 185, "yellow")
    mesh("Number panel", 11438, 0, 750, 14, 220, 185, "navy")
    word("7", 11426, 0, 764, 185, invariant=True)
    mesh("Ferry deck", 16020, 40, -105, 4020, 2410, 157, "navy")
    mesh("Deckhouse", 16670, 40, 52, 1440, 1650, 410, "ivory")
    mesh("Bridge windows", 15937, 40, 285, 30, 1510, 118, "glass")
    mesh("Funnel", 16740, 260, 462, 290, 260, 290, "red")
    mesh("Funnel cap", 16740, 260, 752, 295, 265, 50, "navy")
    # The low parapet is both the visual edge and the driving collision boundary.
    for x in (-1690, 13990):
        mesh("End barrier", x, 0, 0, 75, 11450, 95, "rust", True)
    mesh("Quay barrier", 6150, -5700, 0, 15780, 75, 95, "rust", True)
    mesh("Meridian flood franchise", -335, 815, 451, 1030, 48, 108, "navy")
    word("Quay.Glebia", -335, 786, 471, 69, -90)
    mesh("Workshop tube", -335, 790, 442, 1060, 24, 11, "pinklit")
    for x,y,z,width in ((3990,1360,360,2600),(7660,4,445,1920),(7660,1670,355,2100)):
        mesh("Industrial status ribbon",x,y,z,width,19,19,"cyanlit")

    actors.spawn_actor_from_class(ue.PlayerStart, point(-665, 310, 104))
    sky_light = actors.spawn_actor_from_class(ue.SkyLight, point(0, 0, 2000))
    fill = sky_light.get_component_by_class(ue.SkyLightComponent)
    fill.set_mobility(ue.ComponentMobility.MOVABLE)
    fill.set_intensity(.95)
    fill.set_editor_property("lower_hemisphere_color", ue.LinearColor(.12,.13,.14,1))
    for pitch, yaw, intensity, shadow in [(-52, 34, 3.2, True), (-65, -143, 1.45, False)]:
        light = actors.spawn_actor_from_class(ue.DirectionalLight, point(0, 0, 2100),
                                              ue.Rotator(pitch=pitch, yaw=yaw))
        comp = light.get_component_by_class(ue.DirectionalLightComponent)
        comp.set_mobility(ue.ComponentMobility.MOVABLE)
        comp.set_light_color(ue.LinearColor(1.0, .88, .75, 1) if shadow else ue.LinearColor(.70, .83, 1.0, 1))
        comp.set_intensity(intensity)
        comp.set_cast_shadows(shadow)

def mission_sites():
    base = ue.PortMissionInstance
    by_id = {}
    for actor in actors.get_all_level_actors():
        if not isinstance(actor, base):
            continue
        key = str(actor.get_editor_property("instance_id")).casefold()
        if not key or key == "none":
            raise ValueError(f"Unassigned mission ID: {actor.get_path_name()}")
        if key in by_id:
            raise ValueError(f"Duplicate mission ID {key}: {by_id[key].get_path_name()}, {actor.get_path_name()}")
        by_id[key] = actor
    assert set(by_id) == {"grobla.window", "grobla.door"}, sorted(by_id)
    return by_id


def verify_mission_sites():
    sites = mission_sites()
    assert len({a.get_class().get_path_name() for a in sites.values()}) == 1
    # Two packages can each contribute an actor carrying the same ID.
    # Place the conflicting instance in the persistent level for this check only.
    window = sites["grobla.window"]
    duplicate = actors.spawn_actor_from_class(window.get_class(), ue.Vector(0, 0, 100), ue.Rotator())
    assert duplicate
    duplicate.set_editor_property("instance_id", window.get_editor_property("instance_id"))
    try:
        try:
            mission_sites()
        except ValueError as exc:
            if not str(exc).startswith("Duplicate mission ID grobla.window:"):
                raise
            ue.log("PORT_DUPLICATE_ID_REJECTED " + str(exc))
        else:
            raise AssertionError("Duplicating an active mission ID passed verification")
    finally:
        assert actors.destroy_actor(duplicate)
    assert mission_sites().keys() == sites.keys()


def verify():
    filename = ue.Paths.project_content_dir() + "Port/L_Quayside.umap"
    world = ue.EditorLoadingAndSavingUtils.load_map(filename)
    assert world, filename
    levels = {lvl.get_outermost().get_name() for lvl in ue.EditorLevelUtils.get_levels(world)}
    assert levels == {MAP, ROOT + "/L_Grobla", ROOT + "/L_GroblaObjectives"}, levels
    verify_mission_sites()
    labels = [a.get_actor_label() for a in actors.get_all_level_actors()]
    for label in ("Ferry gate lintel", "Warehouse 03", "Warsztat Lis shutter", "Radio Rysa outside broadcast van",
                  "MOST SOLNY", "MOST WAGI", "Basia door B14", "Grobla appeals office"):
        assert label in labels, label
    for tag in ("PortShutter", "PortOnAir"):
        tagged = [a for a in actors.get_all_level_actors() if a.actor_has_tag(tag)]
        assert len(tagged) == 1 and tagged[0].root_component.mobility == ue.ComponentMobility.MOVABLE, tag
    sign_keys = set()
    for actor in actors.get_all_level_actors():
        if isinstance(actor, ue.TextRenderActor):
            component = actor.get_component_by_class(ue.TextRenderComponent)
            assert component.get_editor_property("font").get_path_name() == SIGN_FONT + ".F_PortSigns"
            text = component.get_editor_property("text")
            if ue.TextLibrary.text_is_culture_invariant(text):
                assert str(text) in {"01", "02", "03", "7", "G-014", "B-14", "B-41", "04.14"}, str(text)
            else:
                table_id, key = ue.TextLibrary.string_table_id_and_key_from_text(text)
                assert str(table_id) == "Port.Signs", table_id
                sign_keys.add(key)
    assert sign_keys and sign_keys == set(ue.StringTableLibrary.get_keys_from_string_table("Port.Signs")), sign_keys
    probe = ue.new_object(ue.TextRenderComponent)
    probe.set_font(assets.load_asset(SIGN_FONT))
    probe.set_world_size(100)
    for glyph in POLISH_GLYPHS:
        probe.set_text(ue.TextLibrary.make_invariant_text(glyph))
        assert probe.get_text_local_size().y > 1, glyph
    assert len(actors.get_all_level_actors()) > 100
    from_path = Path(__file__).parent
    sys.path.insert(0, str(from_path))
    from rehearsal_map import verify as verify_rehearsal
    verify_rehearsal(ue, actors)
    ue.log("PORT_MAP_VERIFIED")

if os.getenv("PORT_MAP_VERIFY") == "1":
    verify()
else:
    world = ue.EditorLoadingAndSavingUtils.new_blank_map(False)
    parent = assets.load_asset("/Engine/BasicShapes/BasicShapeMaterial")
    assert "Color" in [str(n) for n in ue.MaterialEditingLibrary.get_vector_parameter_names(parent)]
    asset_tools = ue.AssetToolsHelpers.get_asset_tools()
    assets.make_directory(ROOT)
    sign_font = make_sign_font()
    for name, value in palette.items():
        path = ROOT + "/MI_" + name
        mat = assets.load_asset(path) if assets.does_asset_exist(path) else asset_tools.create_asset(
            "MI_" + name, ROOT, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
        ue.MaterialEditingLibrary.set_material_instance_parent(mat, parent)
        r, g, b = [int(value[i:i+2],16) for i in (0, 2, 4)]
        rgb = ue.LinearColor()
        rgb.set_from_srgb(ue.Color(r=r, g=g, b=b, a=255))
        ue.MaterialEditingLibrary.set_material_instance_vector_parameter_value(mat, "Color", rgb)
        assert assets.save_loaded_asset(mat, only_if_is_dirty=False)
        materials[name] = mat
    sys.path.insert(0, str(Path(__file__).parent))
    from port_sound import import_sounds
    import_sounds(ue, ROOT)
    import_portraits()
    materials["sky"] = make_sky_material()
    for name, rgb in (("cyanlit", (.08,1.35,1.55)), ("amberlit", (1.72,.69,.19)), ("pinklit", (1.76,.12,.65))):
        materials[name] = luminous_material(name,rgb)
    for name in ("Cube", "Cylinder", "Sphere"):
        shapes[name] = assets.load_asset("/Engine/BasicShapes/" + name)
    from rehearsal_map import build as build_rehearsal
    build_rehearsal(ue, actors, world, mesh, word, point)
    assert ue.EditorLoadingAndSavingUtils.save_map(world, ROOT + "/L_Rehearsal")
    world = ue.EditorLoadingAndSavingUtils.new_blank_map(False)
    marker_blueprint = make_mission_marker_blueprint()
    from grobla import build as build_grobla
    build_grobla(mesh, word, lane)
    assert ue.EditorLoadingAndSavingUtils.save_map(world, ROOT + "/L_Grobla")
    make_grobla_objectives(marker_blueprint)
    world = ue.EditorLoadingAndSavingUtils.new_blank_map(False)
    make_port()
    district = ue.EditorLevelUtils.add_level_to_world(world, ROOT + "/L_Grobla", ue.LevelStreamingAlwaysLoaded)
    assert district, "Grobla sublevel"
    objectives = ue.EditorLevelUtils.add_level_to_world(world, ROOT + "/L_GroblaObjectives",
                                                        ue.LevelStreamingDynamic)
    assert objectives, "Grobla mission-objective sublevel"
    objectives.set_editor_property("initially_loaded", True)
    objectives.set_editor_property("initially_visible", True)
    assert ue.EditorLoadingAndSavingUtils.save_map(world, MAP)
    ue.log("PORT_MAP_CREATED")
