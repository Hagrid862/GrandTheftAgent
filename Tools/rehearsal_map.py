"""Generate the two streets in Ewa's opening using Waterline's meshes and materials."""
import csv
from pathlib import Path

MOVING = ("EwaCurtain", "EwaBoard", "EwaBus")
# Each point is the centre of the bus body. Horizontal tangents let the bus
# enter the fork and pull up alongside either kerb facing down the street.
BUS_LANES = {
    "EwaBusApproach": ((-3430, 160), (-2880, 160)),
    "EwaBusPlacardLane": ((-2880, 160), (-2300, 160), (-1550, 160)),
    "EwaBusShelterLane": ((-2880, 160), (-2300, 486), (-1550, 486)),
}
BUS_HEIGHT = 123


def build(ue, actors, world, mesh, word, point):
    world.get_world_settings().set_editor_property(
        "default_game_mode", ue.load_class(None, "/Script/GrandTheftAgent.RehearsalGame"))

    def sign(key, x, y, z, size, yaw=90):
        return word("Sign." + key, x, y, z, size, yaw, table="Port.Rehearsal")

    def movable(actor, tag=None):
        actor.root_component.set_mobility(ue.ComponentMobility.MOVABLE)
        if tag:
            actor.tags = [ue.Name(tag)]
        return actor

    def attach(child, owner):
        keep = ue.AttachmentRule.KEEP_WORLD
        movable(child).attach_to_actor(owner, "", keep, keep, keep, False)

    sky = mesh("Autumn sky", 0, 0, -18000, 36000, 36000, 36000, "sky", shape="Sphere")
    sky.static_mesh_component.set_cast_shadow(False)
    mesh("Canal water", 0, 0, -100, 12000, 11000, 18, "sea")
    for n in range(18):
        mesh("Ripple", -400 + (n*311) % 790, -2800+n*310, -80, 90+n%4*51, 9, 2, "foam", yaw=6)
    for side in (-1, 1):
        cx = side * 2250
        mesh("Embankment", cx, 0, -168, 3500, 3600, 168, "quay" if side < 0 else "brick")
        mesh("Bus street", cx, 0, 1, 3500, 515, 4, "lane")
        for dx in (-1300, -650, 0, 650, 1300):
            mesh("Lane paint", cx+dx, 0, 6, 112, 11, 1, "paint")
        for y in (-1810, 1810):
            mesh("Garden wall", cx, y, 0, 3520, 30, 103, "slate", True)
        mesh("Street end", side*4000, 0, 0, 30, 3600, 103, "slate", True)
        for y in (-1025, 1025):
            mesh("Canal wall", side*505, y, 0, 28, 1560, 98, "steel", True)
        for x in (side*1100, side*2130, side*3290):
            mesh("Flats above the street", x, -1350, 0, 860, 680, 860, "tiles" if side < 0 else "brick", True)
            mesh("Cornice", x, -1350, 855, 900, 705, 27, "ivory")
            for z in (330, 595):
                for dx in (-255, 0, 255):
                    mesh("Street window", x+dx, -1003, z, 135, 14, 110, "glass")
    mesh("Pedestrian bridge", 0, 0, -45, 1060, 510, 52, "concrete")
    for y in (-250, 250):
        mesh("Bridge rail", 0, y, 58, 1035, 22, 38, "steel", True)
        for x in (-510, -255, 0, 255, 510):
            mesh("Bridge upright", x, y, 4, 18, 19, 84, "steel", True)
    for x, key, facing in ((-750, "Copy", 0), (750, "OldBank", 180)):
        mesh("District name", x, -300, 235, 16, 490, 85, "green")
        mesh("District signpost", x, -300, 0, 18, 18, 236, "steel", True)
        for yaw in (facing, (facing+180) % 360):
            sign(key, x+(11 if yaw == 0 else -11), -300, 249, 40, yaw)

    # Open ground floor. The side walls leave a clear entrance from the street.
    mesh("Pawel's flat", -2750, -950, 0, 930, 45, 318, "tiles", True)
    for x in (-3210, -2290):
        mesh("Flat side", x, -673, 0, 35, 560, 318, "tiles", True)
    mesh("Floorboards", -2750, -665, 4, 905, 540, 4, "umber")
    mesh("Window lintel", -2750, -403, 297, 945, 38, 63, "green")
    sign("Flat", -2750, -380, 303, 37)
    mesh("Curtain rail", -2750, -473, 239, 470, 13, 9, "steel")
    movable(mesh("Maja's curtain", -2750, -473, 24, 408, 13, 215, "wine"), "EwaCurtain")
    mesh("Bedside locker", -3010, -700, 7, 85, 65, 73, "umber", True)
    mesh("Lamp stem", -3010, -700, 81, 8, 8, 65, "steel")
    mesh("Prop lamp", -3010, -700, 142, 49, 49, 27, "amberlit", shape="Cylinder")
    mesh("School sock", -2995, -674, 81, 14, 31, 4, "ivory")
    mesh("Maja's chair", -2750, -611, 37, 52, 48, 9, "rust")
    for dx in (-20, 20):
        for dy in (-17, 17):
            mesh("Chair leg", -2750+dx, -611+dy, 7, 6, 6, 30, "umber")
    mesh("Blanket", -2450, -814, 9, 154, 83, 42, "green", True)
    mesh("Pillow", -2500, -814, 52, 46, 72, 10, "ivory")

    # The bakery awning and its dry twin have the same red and cream stripes.
    for x, y, facing, key in ((2350, -620, 1, "Bakery"), (-1500, 635, -1, "BakeryCopy")):
        mesh("Bakery shop", x, y-facing*170, 3, 840, 350, 370, "brick" if facing == 1 else "tiles", True)
        mesh("Shop window", x, y+facing*12, 72, 610, 11, 151, "glass")
        mesh("Bakery fascia", x, y+facing*22, 265, 810, 22, 92, "green")
        sign(key, x, y+facing*36, 280, 45, 90 if facing == 1 else -90)
        for n in range(9):
            mesh("Striped awning", x+(n-4)*89, y+facing*149, 238, 89, 265, 16,
                 "ivory" if n % 2 else "red")
        if facing == 1:
            mesh("Flood mark", x+320, y+facing*15, 123, 130, 9, 7, "paint")
            word("2116", x+320, y+26, 140, 27, 90, invariant=True)
            for dx in (-170, -100, -30, 40):
                mesh("Bread in window", x+dx, y+24, 83, 43, 14, 20, "yellow", shape="Sphere")

    # The old timetable stands away from the children's shelter.
    mesh("Old stop post", 1300, 775, 0, 22, 22, 250, "steel", True)
    mesh("Timetable case", 1300, 775, 138, 155, 20, 116, "navy")
    sign("Timetable", 1300, 761, 208, 15, -90)
    sign("TimetableRoute", 1300, 761, 163, 16, -90)
    mesh("Stop socket", -1650, 390, 1, 42, 42, 17, "steel")
    board = movable(mesh("Route six placard", 2530, -378, 115, 64, 6, 55, "yellow"), "EwaBoard")
    for dy, yaw in ((5, 90), (-5, -90)):
        attach(word("6", 2530, -378+dy, 118, 47, yaw, invariant=True), board)
    attach(mesh("Placard handle", 2530, -378, 57, 8, 5, 58, "steel"), board)

    lane_type = ue.load_class(None, "/Script/GrandTheftAgent.RouteSixLane")
    space = ue.SplineCoordinateSpace.WORLD
    lanes = {}
    for tag, points in BUS_LANES.items():
        lane = actors.spawn_actor_from_class(lane_type, point(*points[0], BUS_HEIGHT))
        lane.set_actor_label(tag)
        lane.tags = [ue.Name(tag)]
        path = lane.get_editor_property("path")
        path.set_spline_points([point(x, y, BUS_HEIGHT) for x, y in points], space)
        for index in range(len(points)):
            before = max(index - 1, 0)
            after = min(index, len(points) - 2)
            arrive = points[before + 1][0] - points[before][0]
            leave = points[after + 1][0] - points[after][0]
            path.set_tangents_at_spline_point(index, point(arrive, 0, 0), point(leave, 0, 0), space)
        lanes[tag] = lane
    lanes["EwaBusApproach"].set_editor_property("placard_exit", lanes["EwaBusPlacardLane"])
    lanes["EwaBusApproach"].set_editor_property("shelter_exit", lanes["EwaBusShelterLane"])
    mesh("Shelter bus bay", -2025, 350, 1, 1500, 530, 5, "lane")
    for x in (-2080, -1840, -1600):
        mesh("Shelter bay kerb paint", x, 598, 6, 105, 10, 2, "paint")

    bus = movable(mesh("School bus", -3430, 160, 47, 580, 186, 152, "yellow", True), "EwaBus")
    for side in (-1, 1):
        for dx in (-195, -100, -5, 90, 193):
            attach(mesh("Bus window", -3430+dx, 160+side*94, 122, 78, 4, 57, "glass"), bus)
        for dx in (-176, 176):
            attach(mesh("Bus wheel", -3430+dx, 160+side*88, 5, 75, 24, 75, "rubber", shape="Sphere"), bus)
    attach(mesh("Bus windscreen", -3138, 160, 116, 5, 151, 66, "glass"), bus)

    actors.spawn_actor_from_class(ue.PlayerStart, point(-2750, 190, 99), ue.Rotator(yaw=-90))
    for pitch, yaw, intensity in ((-49, 27, 4.1), (-56, -151, 1.8)):
        light = actors.spawn_actor_from_class(ue.DirectionalLight, point(0, 0, 2200), ue.Rotator(pitch=pitch, yaw=yaw))
        comp = light.get_component_by_class(ue.DirectionalLightComponent)
        comp.set_mobility(ue.ComponentMobility.MOVABLE)
        comp.set_intensity(intensity)
        comp.set_cast_shadows(yaw == 27)


def verify(ue, actors):
    world = ue.EditorLoadingAndSavingUtils.load_map(ue.Paths.project_content_dir() + "Port/L_Rehearsal.umap")
    assert world and world.get_world_settings().get_editor_property("default_game_mode").get_name() == "RehearsalGame"
    scene = actors.get_all_level_actors()
    lanes = {}
    space = ue.SplineCoordinateSpace.WORLD
    for tag, points in BUS_LANES.items():
        matches = [actor for actor in scene if actor.actor_has_tag(tag)]
        assert len(matches) == 1, tag
        lane = lanes[tag] = matches[0]
        path = lane.get_editor_property("path")
        assert path.get_number_of_spline_points() == len(points), tag
        for i, (x, y) in enumerate(points):
            position = path.get_location_at_spline_point(i, space)
            assert (position - ue.Vector(x, y, BUS_HEIGHT)).length() < 1., tag
    approach = lanes["EwaBusApproach"]
    for link, tag in (("placard_exit", "EwaBusPlacardLane"), ("shelter_exit", "EwaBusShelterLane")):
        assert approach.get_editor_property(link) == lanes[tag], link
        assert not any(lanes[tag].get_editor_property(exit_name) for exit_name in ("placard_exit", "shelter_exit")), tag
    for tag in MOVING:
        matches = [actor for actor in scene if actor.actor_has_tag(tag)]
        assert len(matches) == 1 and matches[0].root_component.mobility == ue.ComponentMobility.MOVABLE, tag
        if tag == "EwaBoard":
            parts = matches[0].get_attached_actors()
            numbers = [part.get_component_by_class(ue.TextRenderComponent).get_editor_property("text")
                       for part in parts if isinstance(part, ue.TextRenderActor)]
            assert (len(parts) == 3 and len(numbers) == 2 and
                    all(ue.TextLibrary.text_is_culture_invariant(number) and str(number) == "6"
                        for number in numbers) and
                    sum(isinstance(part, ue.StaticMeshActor) for part in parts) == 1), (
                "EwaBoard must identify the route 6 placard with its two numbers and handle")
        if tag == "EwaBus":
            assert matches[0].static_mesh_component.get_collision_profile_name() == "BlockAll", (
                "EwaBus must have a collision shape for the RehearsalGame Pawn-only override")
    expected = {"Sign.Copy", "Sign.OldBank", "Sign.Flat", "Sign.Bakery", "Sign.BakeryCopy",
                "Sign.Timetable", "Sign.TimetableRoute"}
    keys = set()
    timetable_signs = {}
    for actor in scene:
        if isinstance(actor, ue.TextRenderActor):
            value = actor.get_component_by_class(ue.TextRenderComponent).get_editor_property("text")
            if not ue.TextLibrary.text_is_culture_invariant(value):
                table, key = ue.TextLibrary.string_table_id_and_key_from_text(value)
                assert str(table) == "Port.Rehearsal" and key in expected, key
                keys.add(key)
                if key in {"Sign.Timetable", "Sign.TimetableRoute"}:
                    timetable_signs.setdefault(key, []).append(actor)
    assert keys == expected
    board_bottom, board_top = 138, 254
    content = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir()))
    with (content / "PortText/Rehearsal.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = {row["Key"]: row for row in csv.DictReader(stream)}
    for sign_key in ("Sign.Timetable", "Sign.TimetableRoute"):
        assert len(timetable_signs.get(sign_key, [])) == 1, sign_key
        sign = timetable_signs[sign_key][0]
        component = sign.get_component_by_class(ue.TextRenderComponent)
        probe = ue.new_object(ue.TextRenderComponent)
        probe.set_font(component.get_editor_property("font"))
        probe.set_world_size(component.get_editor_property("world_size"))
        bottom = sign.get_actor_location().z
        for language in ("SourceString", "pl"):
            probe.set_text(ue.TextLibrary.make_invariant_text(rows[sign_key][language]))
            bounds = probe.get_text_local_size()
            top = bottom + bounds.z
            assert 0 < bounds.y <= 155 and board_bottom <= bottom < top <= board_top, (
                sign_key, language, bounds.y, bottom, top)
