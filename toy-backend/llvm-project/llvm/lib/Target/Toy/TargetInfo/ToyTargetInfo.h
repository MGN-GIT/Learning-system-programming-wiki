//===-- ToyTargetInfo.h - Toy target registration ---------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Declares the single Target object for Toy. ToyMCTargetDesc.cpp attaches the
// MC factories to it and ToyTargetMachine.cpp attaches the TargetMachine.
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TOY_TARGETINFO_TOYTARGETINFO_H
#define LLVM_LIB_TARGET_TOY_TARGETINFO_TOYTARGETINFO_H

namespace llvm {

class Target;

Target &getTheToyTarget();

} // namespace llvm

#endif // LLVM_LIB_TARGET_TOY_TARGETINFO_TOYTARGETINFO_H