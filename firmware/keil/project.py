"""Generate independent uVision 5 projects from the lab sources."""
from pathlib import Path
import argparse

HERE = Path(__file__).resolve().parent


def make_target(lab):
    files = []
    for src in [lab] + sorted((HERE.parent / "src").glob("*.c")):
        files.append(f"""<File><FileName>{src.name}</FileName><FileType>1</FileType>
        <FilePath>..\\{src.parent.name}\\{src.name}</FilePath></File>""")
    return f"""<Target>
      <TargetName>{lab.stem}</TargetName>
      <ToolsetNumber>0x4</ToolsetNumber><ToolsetName>ARM-ADS</ToolsetName>
      <uAC6>1</uAC6>
      <TargetOption>
        <TargetCommonOption>
          <Device>STM32G474RETx</Device>
          <Vendor>STMicroelectronics</Vendor>
          <PackID>Keil.STM32G4xx_DFP.1.5.0</PackID>
          <Cpu>IRAM(0x20000000-0x20013FFF) IROM(0x8000000-0x807FFFF) CLOCK(16000000) CPUTYPE("Cortex-M4")</Cpu>
          <OutputDirectory>..\\build\\mdk\\{lab.stem}\\</OutputDirectory>
          <OutputName>{lab.stem}</OutputName>
          <CreateExecutable>1</CreateExecutable><CreateHexFile>1</CreateHexFile>
          <DebugInformation>1</DebugInformation>
          <ListingPath>..\\build\\mdk\\{lab.stem}\\</ListingPath>
        </TargetCommonOption>
        <CommonProperty><IncludeInBuild>1</IncludeInBuild></CommonProperty>
        <TargetArmAds>
          <ArmAdsMisc><useUlib>1</useUlib><AdsCpuType>"Cortex-M4"</AdsCpuType></ArmAdsMisc>
          <Cads>
            <Optim>4</Optim><wLevel>3</wLevel><OneElfS>1</OneElfS><v6Lang>3</v6Lang>
            <VariousControls>
              <MiscControls>-std=c11 -ffunction-sections -fdata-sections</MiscControls>
              <Define>STM32G474xx</Define><Undefine></Undefine><IncludePath>..\\include</IncludePath>
            </VariousControls>
          </Cads>
          <LDads>
            <umfTarg>0</umfTarg><ScatterFile>.\\g474.sct</ScatterFile>
            <Misc>--entry=Reset_Handler</Misc>
          </LDads>
        </TargetArmAds>
      </TargetOption>
      <Groups><Group><GroupName>Lab</GroupName><Files>
        {"".join(files)}
      </Files></Group></Groups>
    </Target>"""


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--only", type=int, choices=range(1, 20))
    opt = p.parse_args()
    labs = sorted((HERE.parent / "examples").glob("*.c"))
    if opt.only:
        labs = [lab for lab in labs if lab.stem.startswith(f"{opt.only:02}_")]
    for lab in labs:
        (HERE.parent / "build/mdk" / lab.stem).mkdir(parents=True, exist_ok=True)
    xml = """<?xml version="1.0" encoding="UTF-8" standalone="no" ?>
<Project xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:noNamespaceSchemaLocation="project_projx.xsd">
  <SchemaVersion>2.1</SchemaVersion>
  <Header>uVision Project</Header>
  <Targets>
"""
    for lab in labs:
        path = HERE / (lab.stem + ".uvprojx")
        path.write_text(xml + make_target(lab) + "\n  </Targets>\n</Project>\n", encoding="utf-8")
        print(path.name)


if __name__ == "__main__":
    main()
