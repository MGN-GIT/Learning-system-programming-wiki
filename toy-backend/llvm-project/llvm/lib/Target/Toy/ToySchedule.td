//===-- ToySchedule.td - Toy scheduling model --------------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// A deliberately trivial machine model (see sched-wiki, "SchedModel").
//
// Toy is an in-order, single-issue machine. No per-instruction latencies are
// given (CompleteModel = 0), so the schedulers fall back to default latencies.
// A real target would add ProcResources and SchedWriteRes records here.
//
//===----------------------------------------------------------------------===//

def ToySchedModel : SchedMachineModel {
  let IssueWidth = 1;          // one instruction per cycle
  let MicroOpBufferSize = 0;   // in-order
  let LoadLatency = 2;         // loads take two cycles
  let MispredictPenalty = 3;
  let CompleteModel = 0;       // not every instruction has scheduling info
}