"""Assemble one of the MASM files for Linux.

UASM writes the names that VC6 gives to C and C++ objects. This turns them into
the names that clang uses on Linux.
"""

import re
import subprocess
import sys
from pathlib import Path

TOOLCHAIN = Path(__file__).resolve().parents[2] / "cmake/toolchain"

# The functions that C++ calls. A name says the types of the parameters, so it is not worth a rule.
FUNCTIONS = {
    "decode_coefficients": "_ZN21movie_decoder_huffman19decode_coefficientsEv",
    "media_convert_pixels": "_Z20media_convert_pixelsPjS_i",
    "media_decode_block_8": "_Z20media_decode_block_8PhiP19MediaDecoderContext",
    "media_decode_tile_16": "_Z20media_decode_tile_16PhPvi",
    "media_decode_tile_32": "_Z20media_decode_tile_32PhS_i",
    "media_mad_idct_block": "_Z20media_mad_idct_blockPhi",
    "media_decode_block_16": "_Z21media_decode_block_16PhiP19MediaDecoderContext",
    "media_decode_block_32": "_Z21media_decode_block_32PhiP19MediaDecoderContext",
    "media_decode_ima_stereo": "_Z23media_decode_ima_stereoPhPsiPiS1_",
    "media_write_macroblock_8": "_Z24media_write_macroblock_8PKhS0_Phi",
    "media_decode_block_16_table": "_Z27media_decode_block_16_tablePhiP19MediaDecoderContext",
    "media_decode_block_32_table": "_Z27media_decode_block_32_tablePhiP19MediaDecoderContext",
}


def linux_name(name: str) -> str:
    if match := re.match(r"\?(\w+)@", name):
        return FUNCTIONS.get(match[1], match[1])
    return name[1:] if name.startswith("_") else name


def main() -> None:
    objcopy, source, output, *options = sys.argv[1:]
    subprocess.run([sys.executable, TOOLCHAIN / "uasm.py", "-nologo", "-elf", "-c", *options, "-Fo", output, source],
                   check=True)
    listing = subprocess.run([Path(objcopy).with_name("llvm-nm"), output], check=True, capture_output=True, text=True)
    names = {line.split()[-1] for line in listing.stdout.splitlines() if len(line.split()) > 1}
    renamed = [f"--redefine-sym={name}={linux_name(name)}" for name in sorted(names) if linux_name(name) != name]
    # The renderers change their own instructions, so that section is writable.
    subprocess.run([objcopy, *renamed, "--set-section-flags=_SELFMOD=alloc,load,contents,code", output], check=True)


if __name__ == "__main__":
    main()
