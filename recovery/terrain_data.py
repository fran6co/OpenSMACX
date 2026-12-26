"""Generate lookup tables from source and optionally verify the pinned image.

Generation always validates source ownership and output paths. Recovery builds
also compare the calculated values, storage and relocations against the image.
"""
from math import asin, cos, pi, sin
from pathlib import Path

from match_recovery.object_source import read_objects
from match_recovery.model import Span
from match_recovery.pe_coff import PeImage
from match_recovery.source_inventory import image_pin
from match_recovery.source_replica import artifact_parent


_LANDMARK_TABLES = {
    'terrain_mount_planet.inc': '_MountPlanetTable',
    'terrain_sunny_mesa.inc': '_SunnyMesaTable',
    'terrain_garland_crater.inc': '_GarlandCraterTable',
}

_LANDMARK_WINDOW_PARENT = (
    '?TerrainLandmarkStorageWindowData@@3UTerrainLandmarkStorageWindow@@A')
_POINT_LIGHT_ACCESS_WINDOW_SIZE = 113
_LANDMARK_WINDOW_MEMBERS = (
    ('_MountPlanetTable', 'mount_planet', 98, 0x000),
    ('_SunnyMesaTable', 'sunny_mesa', 98, 0x064),
    ('_AltLightBit2', 'alt_light_bit2', None, 0x0C8),
    ('_GarlandCraterTable', 'garland_crater', 98, 0x13C),
    ('_OceanCornerUVs', 'ocean_corner_uvs', 128, 0x210),
)

_ALTITUDE_TABLES = {
    'terrain_altitude_default.inc': '?AltNaturalDefault@@3PAHA',
    'terrain_altitude_contour.inc': '?AltContour@@3PAHA',
    'terrain_altitude_natural.inc': '?AltNatural@@3PAHA',
}

_LANDMARK_BONUS_TABLES = {
    'terrain_landmark_arid.inc': '?AltTemplateArid@@3PAEA',
    'terrain_landmark_moist.inc': '?AltTemplateMoist@@3PAEA',
    'terrain_landmark_rainy.inc': '?AltTemplateRainy@@3PAEA',
    'terrain_landmark_flat.inc': '?AltTemplateFlat@@3PAEA',
    'terrain_landmark_ocean.inc': '?AltTemplateOcean@@3PAEA',
}


def _terrain_initializer(root: Path, original: Path | None, output: Path, *,
                         output_name: str, unit: str, symbol: str,
                         size: int, signed_pairs: bool = False,
                         unsigned_words: bool = False,
                         accessed_window: bool = False,
                         require_start_only: bool = False,
                         signed_bytes: bool = False, calculated: bytes) -> None:
    if signed_bytes and (signed_pairs or unsigned_words):
        raise ValueError('signed byte initializer cannot use word or pair representation')
    if unsigned_words and (signed_pairs or size % 4):
        raise ValueError('altitude initializer requires complete unsigned words')
    root = root.resolve()
    if original is not None:
        original = original.resolve(strict=True)
    output = output.absolute()
    # This hook is deliberately project-specific, not an arbitrary exporter.
    # Only reviewed terrain tables are selected by the callers below.
    if (output.resolve() != output or output.name != output_name
            or not output.is_relative_to(root / 'build')):
        raise ValueError('terrain initializer must remain in ignored project build context')
    if any(p.is_symlink() for p in (output, *output.parents) if p.is_relative_to(root)):
        raise ValueError('terrain initializer output cannot use aliases')
    pin = image_pin(root)
    binding, = [b for b in read_objects(root, pin)
                if b.unit == unit and b.symbol == symbol]
    if require_start_only and binding.span is not None:
        raise ValueError('accessed-window initializer requires a start-only source binding')
    if binding.span is None and accessed_window:
        # A reviewed memcpy window is not an original allocation upper bound.
        # Only the named landmark template hook opts into this start-only view.
        span = Span(binding.origin.address, binding.origin.address + size)
    elif binding.span is not None and binding.span.end - binding.span.start == size:
        span = binding.span
    else:
        raise ValueError(f'terrain table requires its bounded {size}-byte source interpretation')
    values = calculated
    if len(values) != size:
        raise ValueError(f'{symbol} has the wrong calculated size')
    if original is not None:
        data = original.read_bytes()
        image = PeImage(data, pin)
        # read_initial validates data-section ownership; read independently refuses
        # virtual zero fill. Both must describe the same fully file-backed bytes.
        if image.read(span) != calculated:
            raise ValueError(f'{symbol} differs from the calculated table')
        if any(flags & 0x20000000 for (region, _, _), flags in
               zip(image.sections, image.section_flags)
               if region.start <= span.start and span.end <= region.end):
            raise ValueError('terrain remap cannot use executable storage')
        if image.read_initial(span) != values or image.absolute_sites(span):
            raise ValueError('terrain remap requires file-backed non-relocated byte data')
    if unsigned_words:
        words = [int.from_bytes(values[i:i + 4], 'little')
                 for i in range(0, len(values), 4)]
        rows = [', '.join(f'{word}u' for word in words) + ',']
    elif signed_pairs:
        signed = [value if value < 128 else value - 256 for value in values]
        rows = ['{%d, %d},' % (signed[i], signed[i + 1])
                for i in range(0, len(signed), 2)]
    elif signed_bytes:
        signed = [value if value < 128 else value - 256 for value in values]
        rows = [', '.join(str(value) for value in signed[i:i + 16]) + ','
                for i in range(0, len(signed), 16)]
    else:
        rows = [', '.join(str(value) for value in values[i:i + 16]) + ','
                for i in range(0, len(values), 16)]
    text = '// Generated from source tables; do not edit.\n' + '\n'.join(rows) + '\n'
    # Recheck authoritative inputs before publication. This is a cache, not an
    # acceptance record; native data verification separately checks the object.
    if ((original is not None and original.read_bytes() != data) or image_pin(root) != pin
            or binding not in read_objects(root, pin)):
        raise ValueError('terrain initializer inputs changed during generation')
    artifact_parent(root, output.parent.relative_to(root).as_posix(),
                    excluded_roots=('game', 'libs', 'recovery', 'cmake'))
    if output.exists() and (not output.is_file() or output.stat().st_nlink != 1):
        raise ValueError('terrain initializer output must be an unlinked regular file')
    if not output.exists() or output.read_text() != text:
        output.write_text(text)


def coast_remap() -> bytes:
    # RAINFALL.PCX palette slots in CoastMaskTable order. The first six
    # select binary masks, followed by ten shade ramps and seven blends.
    binary = (5, 148, 67, 131, 180, 201)
    ramps = (
        (7, 9, 11, 13), (39, 41, 43, 45), (193, 194, 195, 196),
        (58, 59, 60, 62), (146, 147, 149, 151), (23, 25, 27, 29),
        (71, 73, 75, 77), (103, 105, 107, 109), (136, 137, 139, 140),
        (116, 118, 119, 121),
    )
    blends = (88, 89, 90, 165, 166, 96, 144)
    return bytes(binary + sum(ramps, ()) + blends)


def altitude_levels(filename: str) -> bytes:
    # The natural bands saturate at 100. River contours are linear.
    natural = (0, 15, 32, 45, 60, 75, 80, 100, 100, 100, 100)
    levels = range(0, 201, 20) if filename == 'terrain_altitude_contour.inc' else natural
    return b''.join(level.to_bytes(4, 'little') for level in levels)


def blit_masks() -> bytes:
    # Feedback taps for the row permutation, indexed by bit width 2..32.
    # Each tuple lists distances from the top bit, which is always set.
    # Preserve the single-bit mask at width 23.
    taps = (
        (1,), (1,), (1,), (2,), (1,), (1,), (2, 3, 4),
        (4,), (3,), (2,), (1, 4, 6), (1, 3, 4), (1, 3, 5), (1,), (2, 3, 5),
        (3,), (7,), (1, 2, 5), (3,), (2,), (1,), (), (1, 3, 4, 6),
        (3,), (1, 2, 6), (1, 2, 5), (3,), (2,), (1, 4, 6), (3,), (2, 6, 7),
    )
    masks = (sum(1 << (width - 1 - offset) for offset in (0, *offsets))
             for width, offsets in enumerate(taps, 2))
    return b''.join(mask.to_bytes(4, 'little') for mask in masks)


def terrain_coast_initializer(root: Path, original: Path | None, output: Path) -> None:
    _terrain_initializer(root, original, output,
                         output_name='terrain_coast_remap.inc', unit='game/icons.cpp',
                         symbol='_TerrainCoastRemapSource', size=53, calculated=coast_remap())


def terrain_landmark_initializer(root: Path, original: Path | None, output: Path) -> None:
    symbol = _LANDMARK_TABLES.get(output.name)
    if symbol is None:
        raise ValueError('unknown terrain landmark initializer')
    _terrain_initializer(root, original, output, output_name=output.name,
                         unit='game/mapwin.cpp', symbol=symbol, size=98,
                         signed_pairs=True, calculated=landmark_textures()[output.name])


def landmark_textures() -> dict[str, bytes]:
    """Texture and quarter-turn pairs in the same radius order as the tile centres."""
    def encode(pairs):
        return bytes(component & 255 for pair in pairs for component in pair)

    absent = (-1, -1)
    mount = [absent] * 49
    mount[0] = (0, 0)
    mesa = [absent] * 49
    crater = [absent] * 49
    crater[:9] = [(-1, 0)] * 9
    for turn in range(4):
        mount[1 + 2 * turn] = (1, turn)
        mount[2 + 2 * turn] = (2, turn)
        mesa[2 + 2 * turn] = (7, turn)
        mesa[9 + turn] = (1 if turn % 2 == 0 else 5, (turn - 1) % 4)
        crater[9 + turn] = (0, (turn + 1) % 4)
        crater[13 + 2 * turn + turn % 2] = crater[9 + turn]
        crater[14 + 2 * turn - turn % 2] = (1, 3 if turn < 2 else 1)

    # The second ring has two opposite pairs of edge textures.
    for first, turn in ((13, 3), (17, 1)):
        mesa[first:first + 4] = [(2, turn), (0, turn), (4, turn ^ 3), (6, turn ^ 3)]
    mesa[21:25] = [(3, turn) for turn in (2, 0, 3, 1)]
    crater[2] = crater[22] = (2, 1)
    crater[6] = crater[21] = (2, 3)
    crater[23] = crater[24] = (1, 0)
    # Row 31 is drawn with texture 2. Only its rotation is negative.
    for turn, first in enumerate((32, 36, 42, 26)):
        crater[first] = crater[first + 1] = (0, turn)
    crater[31] = (2, -1)
    crater[34] = crater[35] = (2, 0)
    crater[38] = (2, 1)
    return {'terrain_mount_planet.inc': encode(mount),
            'terrain_sunny_mesa.inc': encode(mesa),
            'terrain_garland_crater.inc': encode(crater)}


def landmark_light(symbol: str) -> bytes:
    # Signed shade deltas at centres and shared corner indices.
    levels = {
        '_AltLightBit1': {3: (2, 9, 10, 16), 4: (55, 57),
                          -2: (6, 11, 12, 61, 63, 64), -3: (18, 19, 62, 82, 83)},
        '_AltLightBit2': {-2: (2, 3, 4, 57, 58), 1: (6, 7, 8, 63, 64)},
    }
    shade = bytearray(113)
    for delta, sites in levels[symbol].items():
        for site in sites:
            shade[site] = delta & 255
    return bytes(shade)


def landmark_ternary_indices() -> list[int]:
    # Both Windows images have this 3 x 3 x 3 lookup after the crater.
    # Interpreting the index in base three gives one rank per occupied
    # subset on either side. Mixed signs and zero select the middle.
    # No direct caller identifies what the three axes represent.
    indices = []
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            for c in (-1, 0, 1):
                if max(a, b, c) <= 0:
                    index = (7, 4, 5, 1, 6, 2, 3, 0)[-4 * a - 2 * b - c]
                elif min(a, b, c) >= 0:
                    index = (7, 8, 10, 11, 9, 12, 13, 14)[4 * a + 2 * b + c]
                else:
                    index = 7
                indices.append(index)
    return indices


def landmark_indices_initializer(root: Path, original: Path | None, output: Path) -> None:
    """Check alignment between the five mapped members and emit the ternary table."""
    root = root.resolve()
    if original is not None:
        original = original.resolve(strict=True)
    output = output.absolute()
    if (output.resolve() != output or output.name != 'terrain_landmark_indices.inc'
            or not output.is_relative_to(root / 'build')):
        raise ValueError('terrain gap initializer must remain in ignored project build context')
    if any(path.is_symlink() for path in (output, *output.parents)
           if path.is_relative_to(root)):
        raise ValueError('terrain gap initializer cannot use aliases')

    pin = image_pin(root)
    bindings = _landmark_window_bindings(root, pin)
    indices = landmark_ternary_indices()
    if len(indices) != 27:
        raise ValueError('expected three ternary dimensions')
    if original is not None:
        original_bytes = original.read_bytes()
        image = PeImage(original_bytes, pin)
        for left, right in zip(bindings, bindings[1:]):
            end = left.span.end if left.span else left.origin.address + _POINT_LIGHT_ACCESS_WINDOW_SIZE
            gap = Span(end, right.origin.address)
            expected = bytes(-end % 4)
            if left.symbol == '_GarlandCraterTable':
                expected += b''.join(index.to_bytes(4, 'little') for index in indices)
                expected += bytes(-(end + len(expected)) % 8)
            if (image.read(gap) != expected or image.read_initial(gap) != expected
                    or image.absolute_sites(gap)):
                raise ValueError('terrain landmark layout differs from calculated data')
            if any(flags & 0x20000000 for (region, _, _), flags in
                   zip(image.sections, image.section_flags)
                   if region.start <= gap.start and gap.end <= region.end):
                raise ValueError('terrain landmark data cannot come from executable storage')
    text = '// Generated from the ternary index mapping.\n' + ', '.join(map(str, indices)) + '\n'

    if ((original is not None and original.read_bytes() != original_bytes) or image_pin(root) != pin
            or _landmark_window_bindings(root, pin) != bindings):
        raise ValueError('terrain gap initializer inputs changed during generation')
    artifact_parent(root, output.parent.relative_to(root).as_posix(),
                    excluded_roots=('game', 'libs', 'recovery', 'cmake'))
    if output.exists() and (not output.is_file() or output.stat().st_nlink != 1):
        raise ValueError('terrain gap initializer must be an unlinked regular file')
    if not output.exists() or output.read_text() != text:
        output.write_text(text)


def _landmark_window_bindings(root: Path, pin: str):
    """Read and validate the five existing identities backing the chosen view."""
    objects = read_objects(root, pin)
    bindings = []
    base = None
    for symbol, member, size, offset in _LANDMARK_WINDOW_MEMBERS:
        matches = [binding for binding in objects
                   if binding.unit == 'game/mapwin.cpp'
                   and binding.symbol == symbol]
        if len(matches) != 1:
            raise ValueError(f'{symbol} requires one source-owned window member binding')
        binding, = matches
        if (binding.parent_symbol != _LANDMARK_WINDOW_PARENT
                or binding.member_path != (member,)):
            raise ValueError(f'{symbol} no longer binds the expected window member')
        if size is None:
            if binding.span is not None:
                raise ValueError(f'{symbol} must retain its start-only identity')
        else:
            if binding.span is None or binding.span.end - binding.span.start != size:
                raise ValueError(f'{symbol} requires its existing bounded extent')
        if base is None:
            base = binding.origin.address
        if binding.origin.address - base != offset:
            raise ValueError(f'{symbol} differs from the reviewed window member offset')
        bindings.append(binding)
    return tuple(bindings)


def terrain_initializers(root: Path, original: Path | None, directory: Path) -> None:
    terrain_coast_initializer(root, original, directory / 'terrain_coast_remap.inc')
    for filename in _LANDMARK_TABLES:
        terrain_landmark_initializer(root, original, directory / filename)
    landmark_indices_initializer(root, original, directory / 'terrain_landmark_indices.inc')
    for filename in _ALTITUDE_TABLES:
        terrain_altitude_initializer(root, original, directory / filename)
    tables = landmark_tables()
    direction = 'terrain_alt_direction.inc'
    _terrain_initializer(root, original, directory / direction,
                         output_name=direction, unit='game/mapwin.cpp',
                         symbol='?AltDirectionTable@@3PAEA', size=245,
                         calculated=tables[direction])
    for filename, symbol in _LANDMARK_BONUS_TABLES.items():
        _terrain_initializer(root, original, directory / filename, output_name=filename,
                             unit='game/mapwin.cpp', symbol=symbol, size=113,
                             accessed_window=True, calculated=tables[filename])


def verify_decoder_scratch(root: Path, original: Path) -> None:
    """Verify the decoder's two zero-initialized windows without emitting data."""
    pin = image_pin(root)
    image = PeImage(original.read_bytes(), pin)
    objects = read_objects(root, pin)
    for start, end in ((0x009C5000, 0x009C581C), (0x009B2D64, 0x009B3370)):
        bindings = [obj for obj in objects if obj.unit == 'libs/uv/movie_media_decoder.cpp'
                    and obj.origin.address == start and obj.span is None]
        if len(bindings) != 1:
            raise ValueError(f'decoder scratch at {start:#x} requires one start-only binding')
        span = Span(start, end)
        if image.absolute_sites(span) or any(image.read_initial(span)):
            raise ValueError(f'decoder scratch at {start:#x} must be zero-initialized')


def graphicwin_palette_initializer(root: Path, original: Path | None, output: Path) -> None:
    _terrain_initializer(root, original, output,
                         output_name='graphicwin_palette_polynomials.inc',
                         unit='libs/jackal/graphicwin.cpp',
                         symbol='?GraphicWinBlitPolynomialWords@@3PAIA', size=124,
                         calculated=blit_masks(),
                         unsigned_words=True, accessed_window=True,
                         require_start_only=True)

def project_initializers(root: Path, original: Path | None, directory: Path) -> None:
    terrain_initializers(root, original, directory)
    if original is not None:
        verify_decoder_scratch(root, original)
    graphicwin_palette_initializer(
        root, original, directory / 'graphicwin_palette_polynomials.inc')
    caviar_projection_rows_initializer(
        root, original, directory / 'caviar_angle_rows.inc')
    for filename in _POINT_LIGHT_TABLES:
        point_light_initializer(root, original, directory / filename)


_POINT_LIGHT_TABLES = {
    'terrain_point_light_bit1.inc': '_AltLightBit1',
    'terrain_point_light_bit2.inc': '_AltLightBit2',
}


def point_light_initializer(root: Path, original: Path | None, output: Path) -> None:
    symbol = _POINT_LIGHT_TABLES.get(output.name)
    if symbol is None:
        raise ValueError('unknown point-light initializer')
    _terrain_initializer(root, original, output, output_name=output.name,
                         unit='game/mapwin.cpp', symbol=symbol, size=113,
                         accessed_window=True, require_start_only=True,
                         signed_bytes=True, calculated=landmark_light(symbol))


def landmark_tables() -> dict[str, bytes]:
    """Build the 49 tile centres and the 64 corners shared by adjacent tiles."""
    # RadiusOffsetX/Y order. The inner rings put diagonal tiles first,
    # then the intervening edges, then their four tips.
    def ring(r):
        return ([(i, i - r) for i in range(r)]
                + [(r - i, i) for i in range(r)]
                + [(-i, r - i) for i in range(r)]
                + [(i - r, -i) for i in range(r)])

    centres = [(0, 0)] + ring(2)[1:] + [(0, -2)]
    middle = ring(4)
    centres += middle[2::4] + middle[1::2] + [(4, 0), (-4, 0), (0, 4), (0, -4)]
    centres += [(x, y) for x, y in ring(6) if x and y]
    centres += [(0, 6), (6, 0), (0, -6), (-6, 0)]
    corners = [point for r in (1, 3, 5, 7) for point in ring(r)]
    points = centres + corners
    index = {point: i for i, point in enumerate(points)}
    steps = [(0, 0), (-1, 0), (0, -1), (1, 0), (0, 1)]
    directions = bytes(index[x + dx, y + dy] for x, y in centres for dx, dy in steps)

    def heights(*groups):
        values = bytearray(len(points))
        for height, sites in groups:
            for site in sites:
                values[site] = height & 255
        return bytes(values)

    # The canyon and ridge follow the paths in mapwin.cpp. The canyon
    # depresses ten intervening corners as well as the tile centres.
    canyon = (26, 27, 9, 1, 2, 0, 3, 4, 17, 23, 36, 35)
    ridge = (47, 44, 24, 20, 8, 7, 0, 5, 4, 17, 23, 35, 45)
    channel = [(1, 0), (0, 1), (1, -2), (2, -1), (1, 2), (0, 3),
               (-1, 2), (2, -3), (3, -2), (-1, 4)]
    shoulders = [index[x, y] for x, y in corners
                 if (abs(x), abs(y)) == (3, 0)
                 or (abs(x) + abs(y) == 5 and 1 <= abs(x) <= 3)]
    return {
        'terrain_alt_direction.inc': directions,
        'terrain_landmark_arid.inc': heights((17, [0]), (20, [49, 52]), (15, [50, 51])),
        'terrain_landmark_moist.inc': heights((60, [14, 15, 18, 19] + shoulders),
                                              (30, [21, 22])),
        'terrain_landmark_flat.inc': heights((25, range(9)), (25, range(49, 65))),
        'terrain_landmark_rainy.inc': heights((-50, canyon), (-50, [index[point] for point in channel])),
        'terrain_landmark_ocean.inc': heights((80, ridge)),
    }


def terrain_altitude_initializer(root: Path, original: Path | None, output: Path) -> None:
    symbol = _ALTITUDE_TABLES.get(output.name)
    if symbol is None:
        raise ValueError('unknown terrain altitude initializer')
    _terrain_initializer(root, original, output, output_name=output.name,
                         unit='game/map_grid.cpp', symbol=symbol, size=44,
                         unsigned_words=True, calculated=altitude_levels(output.name))


_CAVIAR_PROJECTION_TABLE = Span(0x006A5A00, 0x006A5A60)
_CAVIAR_PROJECTION_ROWS = Span(0x00699100, 0x006A5A00)
_CAVIAR_PROJECTION_ROW_SIZE = 0x860
_CAVIAR_PROJECTION_ROW_COUNT = 24
_CAVIAR_PROJECTION_ROW_SYMBOL = '?CaviarProjectionAngleData@@3PAY0IGA@EA'


def caviar_projection_rows() -> bytes:
    """Quantize the elevation of one direction relative to another."""
    # The rasterizer scales a quadrant to 23 steps and a turn to 89.
    # A pole has just one sample. The equator repeats so a lookup starting
    # at 89 - azimuth can cross the last band without wrapping its index.
    quadrant = 23
    turn = 89
    step = pi / (2 * quadrant)
    azimuths = [cos(2 * pi * k / turn) for k in range(turn)]
    rows = bytearray()
    for i in range(quadrant + 1):
        row = bytearray([quadrant - i])
        for j in range(1, quadrant + 1):
            vertical = cos(i * step) * cos(j * step)
            horizontal = sin(i * step) * sin(j * step)
            for azimuth in azimuths:
                # The projection folds opposite normals onto one hemisphere.
                dot = vertical + horizontal * azimuth
                row.append(round(asin(min(1.0, abs(dot))) / step))
        row.extend(row[-turn:])
        rows.extend(row)
        rows.extend(bytes(-len(row) % 8))
    return bytes(rows)


def caviar_projection_rows_initializer(root: Path, original: Path | None,
                                        output: Path) -> None:
    root = root.resolve()
    if original is not None:
        original = original.resolve(strict=True)
    output = output.absolute()
    expected_parent = root / "build/recovery/preparation/terrain-data"
    if (output.resolve() != output or output.name != "caviar_angle_rows.inc"
            or output.parent != expected_parent):
        raise ValueError("Caviar row initializer must remain in the existing ignored preparation directory")
    if any(path.is_symlink() for path in (output, *output.parents)
           if path.is_relative_to(root)):
        raise ValueError("Caviar row initializer cannot use path aliases")

    pin = image_pin(root)
    bindings = [item for item in read_objects(root, pin)
                if item.unit == "libs/caviar/caviar_angles.cpp"
                and item.origin.address == _CAVIAR_PROJECTION_ROWS.start and item.span is None
                and item.symbol == _CAVIAR_PROJECTION_ROW_SYMBOL]
    if len(bindings) != 1:
        raise ValueError("Caviar rows require exactly one v1 start-only source binding")

    rows = caviar_projection_rows()
    if original is not None:
        original_bytes = original.read_bytes()
        image = PeImage(original_bytes, pin)
        table = image.read_initial(_CAVIAR_PROJECTION_TABLE)
        pointers = [int.from_bytes(table[index:index + 4], "little")
                    for index in range(0, len(table), 4)]
        expected = [_CAVIAR_PROJECTION_ROWS.start + row * _CAVIAR_PROJECTION_ROW_SIZE for row in range(_CAVIAR_PROJECTION_ROW_COUNT)]
        if pointers != expected or len(pointers) != _CAVIAR_PROJECTION_ROW_COUNT:
            raise ValueError("Caviar pointer table no longer describes the reviewed 24-row window")
        if any(address not in image.relocations
               for address in range(_CAVIAR_PROJECTION_TABLE.start, _CAVIAR_PROJECTION_TABLE.end, 4)):
            raise ValueError("each Caviar row pointer must retain its original relocation")
        if len(image.absolute_sites(_CAVIAR_PROJECTION_TABLE)) != _CAVIAR_PROJECTION_ROW_COUNT:
            raise ValueError("unexpected relocation set in Caviar pointer table")

        if image.read(_CAVIAR_PROJECTION_ROWS) != rows:
            raise ValueError("calculated Caviar directions differ from the pinned table")
        if image.read_initial(_CAVIAR_PROJECTION_ROWS) != rows or image.absolute_sites(_CAVIAR_PROJECTION_ROWS):
            raise ValueError("Caviar row bytes must remain file-backed and relocation-free")
    if len(rows) != _CAVIAR_PROJECTION_ROW_SIZE * _CAVIAR_PROJECTION_ROW_COUNT:
        raise ValueError("Caviar row accessed window changed size")
    text = "// Generated from Caviar projection angles; do not edit.\n"
    text += "\n".join(
        ", ".join(f"0x{byte:02x}" for byte in rows[offset:offset + 16]) + ","
        for offset in range(0, len(rows), 16)
    ) + "\n"

    if ((original is not None and original.read_bytes() != original_bytes) or image_pin(root) != pin
            or bindings[0] not in read_objects(root, pin)):
        raise ValueError("pinned inputs changed during Caviar row generation")
    artifact_parent(root, output.parent.relative_to(root).as_posix(),
                    excluded_roots=("game", "libs", "recovery", "cmake"))
    if output.exists() and (not output.is_file() or output.stat().st_nlink != 1):
        raise ValueError("Caviar generated include must be an unlinked regular file")
    if not output.exists() or output.read_text() != text:
        output.write_text(text)
