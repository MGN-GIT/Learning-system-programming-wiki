# STEP 3: the MC library (assembly syntax, instruction printer, MC factories).
# No code emitter / asm backend: Toy emits assembly text only.
add_llvm_component_library(LLVMToyDesc
  ToyInstPrinter.cpp
  ToyMCAsmInfo.cpp
  ToyMCTargetDesc.cpp

  LINK_COMPONENTS
  MC
  Support
  TargetParser
  ToyInfo

  ADD_TO_COMPONENT
  Toy
  )