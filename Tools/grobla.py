"""Street layout and architecture of Glebia's first housing district, in UE centimetres."""


def build(mesh, word, lane):
    # Two gaps line up on both banks; each bridge has a clear 12 m carriageway.
    for y in (5700, 8500):
        for lo, hi in ((-1690, 1030), (2370, 11230), (12570, 13990)):
            mesh("Canal parapet", (lo+hi)/2, y, 0, hi-lo, 55, 96, "navy", True)
    mesh("Grobla foundation", 6150, 13200, -140, 15740, 9450, 140, "steel")
    mesh("Grobla yard", 6150, 13200, 0, 15720, 9400, 6, "road")
    for x in (-1690, 13990):
        mesh("Estate rail", x, 13200, 0, 65, 9450, 100, "navy", True)
    mesh("Outer embankment", 6150, 17900, 0, 15745, 70, 120, "navy", True)

    for x, name, sign_key, color in ((1700, "MOST SOLNY", "Bridge.Salt", "amberlit"),
                                      (11900, "MOST WAGI", "Bridge.WeighHouse", "cyanlit")):
        mesh(name, x, 7100, -85, 1400, 3000, 88, "steel")
        for side in (-1, 1):
            mesh("Bridge baffle", x+side*680, 7100, 3, 35, 2850, 86, "steel", True)
            mesh("Bridge luminous rail", x+side*680, 7100, 88, 39, 2850, 13, color)
        for y in (5610, 8520):
            for side in (-1, 1):
                mesh("Gantry leg", x+side*684, y, 0, 52, 48, 520, "steel", True)
            mesh("Bridge legend", x, y, 505, 1420, 64, 112, "navy")
            for face in (-1, 1):
                word(sign_key, x, y+face*34, 524, 64, face*90)
        lane([(x, 2080), (x, 9600), (x, 13400)], 930, "paint", 8)
    lane([(1700, 9600), (11900, 9600)], 940, "foam", 9)
    lane([(1700, 13400), (11900, 13400)], 960, "yellow", 9)
    lane([(11900, 0), (13020, 1450), (11900, 2850)], 910, "paint", 9)
    # The pump clock, lit doors and appeals window can all be seen from ground level.
    mesh("Grobla appeals office", 11200, 10640, 5, 720, 470, 340, "navy", True)
    mesh("Ticket window", 11200, 10400, 88, 360, 12, 144, "glass")
    mesh("Office lightbox", 11200, 10385, 251, 690, 18, 83, "steel")
    word("Appeals.Window", 11200, 10370, 261, 62, -90)
    receipt = word("G-014", 11342, 10378, 118, 38, -90, invariant=True)
    receipt.tags = ["GroblaReceipt"]
    mesh("Appeals light", 11200, 10380, 337, 737, 31, 12, "cyanlit")
    for x in (1000, 4100, 7000, 9950, 12800):
        h = 1000 + (x % 3)*180
        mesh("Grobla apartment block", x, 15950, 5, 1700, 2300, h, "slate", True)
        mesh("Housing plinth", x, 14810, 5, 1780, 39, 182, "navy")
        for z in range(240, h-90, 190):
            mesh("Gallery deck", x, 14770, z, 1780, 100, 25, "steel")
            for dx in (-655, -320, 45, 450):
                mesh("Apartment window", x+dx, 14790, z+45, 190, 22, 75,
                     "amberlit" if (dx+z)%3 else "glass")
        mesh("House number panel", x, 14775, 120, 330, 15, 105, "navy")
        if x == 4100:
            mesh("Basia door B14", x, 14740, 7, 165, 48, 238, "green", True)
            word("B-14", x, 14712, 118, 52, -90, invariant=True)
            mesh("Biometric reader B41", x+131, 14722, 107, 90, 45, 93, "navy")
            mesh("Reader signal", x+131, 14695, 190, 85, 6, 8, "pinklit")
            word("B-41", x+131, 14695, 141, 27, -90, invariant=True)
            word("Reader.Vacant", x+131, 14695, 117, 18, -90)
            mesh("Pump clock face", x, 14705, 620, 370, 45, 250, "navy")
            word("04.14", x, 14674, 652, 98, -90, invariant=True)
            mesh("Clock vane", x, 14705, 866, 408, 49, 18, "pinklit")
            word("Appeals.Arrow", x+565, 14745, 188, 39, -90)
    for x in (4050, 6650, 9000):
        mesh("District heating conduit", x, 11550, 6, 1750, 420, 290, "green", True)
        mesh("Manifold light", x, 11332, 180, 1300, 12, 24, "cyanlit")
    for x in (2800, 6500, 9400):
        mesh("Estate canopy", x, 12600, 335, 550, 265, 22, "navy")
        for dx in (-240,240):
            mesh("Canopy post",x+dx,12680,4,22,22,336,"steel",True)
    # Repeated high-water marks connect the new estate to the older dock.
    for x, y, sign_key in ((-650, 2000, "Gauge.Basin"), (13000, 5010, "Gauge.Grobla"),
                           (10600, 14670, "Gauge.Level")):
        mesh("Flood gauge", x, y, 0, 66, 55, 910, "navy", True)
        for z in range(124, 830, 95):
            mesh("Gauge graduation", x, y-32, z, 57, 14, 14, "cyanlit")
        mesh("Concession sign", x, y, 800, 700, 52, 129, "navy")
        word(sign_key, x, y-29, 831, 57, -90)
