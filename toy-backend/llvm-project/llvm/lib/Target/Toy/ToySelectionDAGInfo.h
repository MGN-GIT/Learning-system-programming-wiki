//===-- ToySelectionDAGInfo.h - Toy SelectionDAG info -----------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 5: the ToyISD opcodes (CALL, RET_GLUE, WRAPPER) are declared as SDNode
// records in ToyInstrInfo.td; -gen-sd-node-info turns them into the ToyISD
// enum (GET_SDNODE_ENUM) and a description table (GET_SDNODE_DESC) that gives
// SelectionDAG their names (for -debug / -view-isel-dags) and type profiles.
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TOY_TOYSELECTIONDAGINFO_H
#define LLVM_LIB_TARGET_TOY_TOYSELECTIONDAGINFO_H

#include "llvm/CodeGen/SelectionDAGTargetInfo.h"

#define GET_SDNODE_ENUM
#include "ToyGenSDNodeInfo.inc"

namespace llvm {

class ToySelectionDAGInfo : public SelectionDAGGenTargetInfo {
public:
  ToySelectionDAGInfo();
};

} // namespace llvm

#endif // LLVM_LIB_TARGET_TOY_TOYSELECTIONDAGINFO_H