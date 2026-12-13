"""Run the portable tests on an emulated Cortex-M0. Requires arm-none-eabi and unicorn."""
import subprocess
import tempfile
from pathlib import Path
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_PC, UC_ARM_REG_SP

with tempfile.TemporaryDirectory() as tmp:
    elf = Path(tmp) / "tests.elf"
    binary = elf.with_suffix(".bin")
    subprocess.run(["arm-none-eabi-gcc", "-mthumb", "-mcpu=cortex-m0", "-Os", "-std=c11",
                    "-ffunction-sections", "-fdata-sections", "-nostartfiles", "-DTEST_M0",
                    "-Ifirmware/src", "-Ifirmware/include", "firmware/src/players.c", "tests/players.c",
                    "-Wl,-Ttext=0x10000000,--entry=main,--gc-sections", "--specs=nosys.specs",
                    "-o", elf], check=True)
    subprocess.run(["arm-none-eabi-objcopy", "-O", "binary", elf, binary], check=True)
    symbols = subprocess.check_output(["arm-none-eabi-nm", elf], text=True)
    main = next(int(s.split()[0],16) for s in symbols.splitlines() if s.endswith(" T main"))
    m = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
    m.mem_map(0x10000000, 0x200000)
    m.mem_map(0x20000000, 0x42000)
    m.mem_write(0x10000000, binary.read_bytes())
    end = 0x101f0000
    m.reg_write(UC_ARM_REG_SP, 0x20041000)
    m.reg_write(UC_ARM_REG_LR, end+1)
    m.emu_start(main+1, end, count=2000000)
    assert m.reg_read(UC_ARM_REG_PC) == end, hex(m.reg_read(UC_ARM_REG_PC))
    assert m.reg_read(UC_ARM_REG_R0) == 0, "assertion at line %d" % m.reg_read(UC_ARM_REG_R0)
    print("PASS emulated ARM logic tests")
