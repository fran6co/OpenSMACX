"""Synthetic controls for the actual configure-time terrain data hook.

No proprietary image bytes, native compilation or gameplay execution. Source
and PE parsing plus artifact_parent are the installed package's real APIs.
Git writes are confined to disposable pytest-owned synthetic repositories.
"""
import importlib.util
from pathlib import Path
import re
import struct
import subprocess

import pytest



ROOT = Path(__file__).resolve().parents[2]
PAYLOAD = bytes((index * 37 + 19) % 256 for index in range(53))


@pytest.fixture
def hook():
    spec = importlib.util.spec_from_file_location(
        'terrain_data_under_test', ROOT / 'recovery/terrain_data.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.coast_remap = lambda: PAYLOAD
    return module


def git(root, *arguments):
    result = subprocess.run(['git', *arguments], cwd=root,
                            capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    return result


def test_landmark_index_and_rotation_exceptions(hook):
    crater = hook.landmark_textures()['terrain_garland_crater.inc']
    assert struct.unpack_from('bb', crater, 2 * 31) == (2, -1)
    assert struct.unpack_from('bb', crater, 2 * 32) == (0, 0)
    indices = hook.landmark_ternary_indices()
    assert len(indices) == 27
    assert sorted(set(indices)) == list(range(15))
    assert indices.count(7) == 13
    assert (indices[0], indices[13], indices[-1]) == (0, 7, 14)


def test_actual_product_altitude_arrays_use_generated_initializers(tmp_path):
    import shutil
    compiler = shutil.which('g++')
    if compiler is None:
        pytest.skip('host C++ compiler required')
    source = (ROOT / 'game/map_grid.cpp').read_text()
    definitions = []
    for name, filename in [('AltNaturalDefault', 'terrain_altitude_default.inc'),
                           ('AltContour', 'terrain_altitude_contour.inc'),
                           ('AltNatural', 'terrain_altitude_natural.inc')]:
        definition, = re.findall(r'(?:uint32_t|int) ' + name + r'\[11\] = \{.*?\};', source, re.S)
        definitions.append(definition)
        values = list(range(11))
        (tmp_path / filename).write_text(','.join(f'{value}u' for value in values))
    harness = '#include <cassert>\ntypedef unsigned int uint32_t;\n' + '\n'.join(definitions)
    harness += '''
int main() {
    static_assert(sizeof(AltNatural) == 44, "real bounded array");
    static_assert(sizeof(AltNaturalDefault) == 44, "real default array");
    static_assert(sizeof(AltContour) == 44, "real contour array");
    for (int i=0; i<11; ++i) {
        assert(AltNatural[i] == static_cast<unsigned>(i));
        assert(AltNaturalDefault[i] == static_cast<unsigned>(i));
        assert(AltContour[i] == static_cast<unsigned>(i));
    }
    AltNatural[3] = 999;
    assert(AltNaturalDefault[3] == 3 && AltContour[3] == 3);
}
'''
    cpp = tmp_path / 'arrays.cpp'
    cpp.write_text(harness)
    exe = tmp_path / 'arrays'
    built = subprocess.run([compiler, '-std=c++11', str(cpp), '-o', str(exe)],
                           capture_output=True, text=True)
    assert built.returncode == 0, built.stderr
    assert subprocess.run([str(exe)]).returncode == 0
