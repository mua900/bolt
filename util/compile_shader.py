import argparse
import subprocess
import os.path
import shutil

from typing import List
from pathlib import Path

# @sync
ShaderEntryPoint : str = "shader_main"

def to_spirv_cross_stage_name(stage_name : str) -> str:
    if stage_name == "vertex":
        return "vert"
    elif stage_name == "fragment":
        return "frag"
    elif stage_name == "compute":
        return "comp"
    else:
        return "invalid" # spirv-cross will produce an error

def compile_shaders(shaders : List[str], shader_stage : str, directory : Path, reflect_dir : Path) -> bool:
    stage_argument = ""
    if shader_stage == "vertex":
        stage_argument = "vs"
    elif shader_stage == "fragment":
        stage_argument = "ps"
    else:
        print(f"Invalid shader stage argument {stage_argument}")
        return False

    shader_model = "_6_0"
    target = stage_argument + shader_model

    dxc_available : bool = shutil.which("dxc") is not None
    spirv_cross_available : bool = shutil.which("spirv-cross") is not None
    shader_cross_available : bool = shutil.which("shadercross") is not None

    for shader in shaders:
        path = Path(shader).stem

        spv_out : Path = directory / f"{path}.spv"
        dxil_out : Path = directory / f"{path}.dxil"
        msl_out : Path = directory / f"{path}.msl"

        reflect_out : Path = reflect_dir / f"{path}.json" if reflect_dir else None

        command_spv : str = None
        command_dxil : str = None
        command_msl : str = None
        command_reflect : str = None

        # these two paths do different things for dxil
        # shadercross compiles to spirv and later uses spirv-cross to convert spirv to dxil
        # whereas if you have dxc installed it is used to directly output dxil

        if shader_cross_available:
            command_spv = ["shadercross", shader, "-s", "HLSL", "-d", "SPIRV", "-e", ShaderEntryPoint, "-t", shader_stage, "-o", spv_out]
            command_dxil = ["shadercross", shader, "-s", "HLSL", "-d", "DXIL", "-e", ShaderEntryPoint, "-t", shader_stage, "-o", dxil_out]
            command_msl = ["shadercross", shader, "-s", "HLSL", "-d", "MSL", "-e", ShaderEntryPoint, "-t", shader_stage, "-o", msl_out]
            if spirv_cross_available and reflect_out:
                command_reflect = ["spirv-cross", spv_out, "--reflect", "--output", reflect_out]
        elif dxc_available:
            command_spv = ["dxc", "-spirv", "-T", target, "-E", ShaderEntryPoint, shader, "-Fo", spv_out]
            command_dxil = ["dxc", "-T", target, "-E", ShaderEntryPoint, shader, "-Fo", dxil_out]
            if spirv_cross_available:
                command_msl = ["spirv-cross", "--msl", spv_out, "--stage", to_spirv_cross_stage_name(shader_stage), "--output", msl_out]
                if reflect_out:
                    command_reflect = ["spirv-cross", spv_out, "--reflect", "--output", reflect_out]


        print("spirv command:", command_spv)
        print("dxil  command:", command_dxil)
        print("msl   command:", command_msl)
        print("reflect command:", command_reflect)

        subprocess.run(command_dxil, check=True)
        subprocess.run(command_spv, check=True)

        if shader_cross_available or (dxc_available and spirv_cross_available):
            subprocess.run(command_msl, check=True)

        if spirv_cross_available and reflect_out:
            subprocess.run(command_reflect, check=True)

    return True

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('directory')
    parser.add_argument('-reflect_dir')
    parser.add_argument('-vertex', action="append")
    parser.add_argument('-fragment', action="append")

    args = parser.parse_args()

    if not args.directory:
        print("Please provide the output directory for shaders")
        return

    directory : Path = Path(args.directory)
    reflect = Path(args.reflect_dir) if args.reflect_dir else None

    if args.vertex:
        compile_shaders(args.vertex, "vertex", directory, reflect)
    if args.fragment:
        compile_shaders(args.fragment, "fragment", directory, reflect)

    if not (args.vertex or args.fragment):
        print("Please provide shaders to compile")

if __name__ == "__main__":
    main()
