"""Make shadow-only meshes for the shared broom and small, unrigged enemy bodies.

Run from SeasonAtlas with Python 3. Local glTF coordinates are metres, Y up.
Cross sections were measured from the original Broom, Body03 and Body08.
"""
import math
from pathlib import Path
from shadow_shapes import write_glb


def loft(rings, sides, vertical=False):
    """Connect elliptical rings and close both ends with outward winding."""
    def point(axial, y, z):
        return (-y, axial, z) if vertical else (axial, y, z)

    rows = []
    for x, y, z, ry, rz in rings:
        rows.append([point(x, y + ry * math.cos(math.tau*i/sides),
                           z + rz * math.sin(math.tau*i/sides)) for i in range(sides)])
    for a, b in zip(rows, rows[1:]):
        for i in range(sides):
            yield a[i-1], a[i], b[i-1]
            yield b[i-1], a[i], b[i]
    for i in range(1, sides-1):
        yield rows[0][0], rows[0][i+1], rows[0][i]
        yield rows[-1][0], rows[-1][i], rows[-1][i+1]


def broom():
    # Keep the fanned tail, curved handle and hanging charm. Skip individual fibres.
    yield from loft([(-1.775,.041,0,.149,.317),(-1.45,.038,0,.152,.289),
                     (-1.12,.060,0,.128,.213),(-.93,.100,0,.132,.162),
                     (-.81,.145,0,.122,.122),(-.66,.180,0,.079,.084)], 8)
    yield from loft([(-.85,.165,0,.043,.043),(-.30,.205,.007,.036,.036),
                     (.3,.24,0,.04,.04),(.56,.26,-.01,.043,.043),
                     (.85,.31,-.024,.031,.031),(1.06,.37,-.021,.032,.032),
                     (1.17,.42,-.016,.032,.032)], 6)
    yield from loft([(-.79,.065,.144,.082,.061),(-.61,-.123,.198,.109,.047),
                     (-.50,-.142,.186,.078,.032)], 5)


def mob():
    # A shared rounded head, sleeves, flared dress and boots in the common rest pose.
    yield from loft([(.185,0,-.028,.090,.065),(.226,0,-.021,.136,.094),
                     (.316,0,-.014,.145,.122),(.381,0,-.010,.132,.105),
                     (.429,0,-.012,.094,.081),(.464,0,-.012,.043,.037)], 10, True)
    yield from loft([(.024,0,-.019,.154,.113),(.064,0,-.016,.145,.101),
                     (.117,0,-.011,.089,.062),(.181,0,-.009,.073,.059),
                     (.217,0,-.012,.055,.047)], 10, True)
    for side in (-1,1):
        yield from loft([(.089,.118*side,.006,.019,.024),
                         (.124,.103*side,.004,.039,.043),
                         (.173,.082*side,0,.035,.04)], 6, True)
        yield from loft([(.000,.064*side,.088,.031,.041),
                         (.033,.064*side,.081,.043,.055),
                         (.065,.064*side,.06,.029,.037)], 6, True)


if __name__ == '__main__':
    dest = Path(__file__).resolve().parent/'Proxies'
    dest.mkdir(exist_ok=True)
    for name, shape in [('Broom', broom), ('Mob', mob)]:
        print(name, write_glb(dest/('SM_Shadow_'+name+'.glb'), shape()))
