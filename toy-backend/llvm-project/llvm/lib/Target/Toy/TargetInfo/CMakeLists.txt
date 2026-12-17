# STEP 1: the TargetInfo library only registers the name "toy".
add_llvm_component_library(LLVMToyInfo
  ToyTargetInfo.cpp

  LINK_COMPONENTS
  MC
  Support

  ADD_TO_COMPONENT
  Toy
  )