# Toy: a tutorial 32-bit RISC backend (assembly output only).
# Build with:  -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Toy
add_llvm_component_group(Toy)

# STEP 2: TableGen. Each line generates one ToyGen*.inc file from Toy.td.
set(LLVM_TARGET_DEFINITIONS Toy.td)

llvm_tablegen(ToyGenRegisterInfo.inc -gen-register-info)
llvm_tablegen(ToyGenInstrInfo.inc -gen-instr-info)
llvm_tablegen(ToyGenAsmWriter.inc -gen-asm-writer)
llvm_tablegen(ToyGenDAGISel.inc -gen-dag-isel)
llvm_tablegen(ToyGenCallingConv.inc -gen-callingconv)
llvm_tablegen(ToyGenSubtargetInfo.inc -gen-subtarget)
llvm_tablegen(ToyGenSDNodeInfo.inc -gen-sd-node-info)

add_public_tablegen_target(ToyCommonTableGen)

# STEPS 4-9: the CodeGen library.
add_llvm_target(ToyCodeGen
  ToyAsmPrinter.cpp
  ToyFrameLowering.cpp
  ToyInstrInfo.cpp
  ToyISelDAGToDAG.cpp
  ToyISelLowering.cpp
  ToyMCInstLower.cpp
  ToyRegisterInfo.cpp
  ToySelectionDAGInfo.cpp
  ToySubtarget.cpp
  ToyTargetMachine.cpp

  LINK_COMPONENTS
  AsmPrinter
  CodeGen
  CodeGenTypes
  Core
  MC
  SelectionDAG
  Support
  Target
  TargetParser
  ToyDesc
  ToyInfo

  ADD_TO_COMPONENT
  Toy
  )

add_subdirectory(MCTargetDesc)
add_subdirectory(TargetInfo)