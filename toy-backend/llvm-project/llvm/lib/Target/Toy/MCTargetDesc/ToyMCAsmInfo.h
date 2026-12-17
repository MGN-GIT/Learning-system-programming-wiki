//===-- ToyMCAsmInfo.h - Toy assembly syntax --------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// STEP 3 (MC layer): MCAsmInfo describes the *syntax* of the assembly file:
// comment character, label prefixes, directives. It knows nothing about
// instructions. See mc-wiki, "MCAsmInfo and the InstPrinter".
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TOY_MCTARGETDESC_TOYMCASMINFO_H
#define LLVM_LIB_TARGET_TOY_MCTARGETDESC_TOYMCASMINFO_H

#include "llvm/MC/MCAsmInfoELF.h"

namespace llvm {
class Triple;

class ToyMCAsmInfo : public MCAsmInfoELF {
public:
  explicit ToyMCAsmInfo(const Triple &TT, const MCTargetOptions &Options);
};

} // namespace llvm

#endif // LLVM_LIB_TARGET_TOY_MCTARGETDESC_TOYMCASMINFO_H