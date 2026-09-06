from pathlib import Path
import shutil, subprocess
root=Path(__file__).resolve().parents[1]
out=root/'build'; out.mkdir(exist_ok=True)
nasm=shutil.which('nasm')
if not nasm: raise SystemExit('NASM is required. Install NASM and put it in PATH.')
items=[('dcms_stage1.asm','stage1.bin'),('dcms_stage2.asm','stage2.bin'),('dos_kernel.asm','kernel.bin')]
for src,dst in items: subprocess.run([nasm,'-f','bin',str(root/'src'/src),'-o',str(out/dst)],check=True)
assert (out/'stage1.bin').stat().st_size==512
assert (out/'stage2.bin').stat().st_size==16384
assert (out/'kernel.bin').stat().st_size==32768
img=out/'D-OS-1.0.img'; img.write_bytes(b'\0'*(100*512))
with img.open('r+b') as f:
    for lba,name in [(0,'stage1.bin'),(1,'stage2.bin'),(33,'kernel.bin')]:
        data=(out/name).read_bytes(); f.seek(lba*512); f.write(data)
print(img)
