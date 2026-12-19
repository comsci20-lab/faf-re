// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

namespace moho
{
  /**
   * Added in our engine implementation: the threads `PlaceCurrentThread` knows
   * how to place.
   */
  enum class EThreadRole
  {
    Main,       // WinMain: rendering, UI, sync apply
    Sim,        // CSimDriver::ThreadCreateSim
    Issue,      // CSimDriver::ThreadRun
    SimWorker,  // CSimWorkerPool
    UserWorker, // CUserWorkerPool
  };

  /**
   * Added in our engine implementation: `sys_ThreadPlacement`, a process-local console
   * variable seeded from `/threadplacement N` on the command line (-1 until first use).
   * - 0: the OS decides, as the original did;
   * - 1: ideal-processor hints (`SetThreadIdealProcessorEx`), which the scheduler may still
   *      override when the core is busy;
   * - 2: hard affinity to one logical processor (`SetThreadGroupAffinity`).
   * Each thread is placed when it starts, the main thread at startup. Placement cannot change
   * results: every thread that does sim arithmetic sets its FPU state explicitly.
   */
  extern int sys_ThreadPlacement;

  /**
   * Added in our engine implementation: places the calling thread according to `sys_ThreadPlacement`. The plan is made
   * once from `GetLogicalProcessorInformationEx`: the main.
   */
  void PlaceCurrentThread(EThreadRole role, unsigned int index = 0);

  /**
   * Added in our engine implementation: `--cpus <list>` for a server sharing a machine, for example "8-15" or
   * "0,2,4,6".
   */
  [[nodiscard]] bool AssignProcessCpus(const char* cpuList);

  /**
   * Added in our engine implementation: a server decides its CPUs from outside, through `--cpus`, taskset or a
   * container's CPU set. The game never calls it, so it keeps FAF's behaviour.
   */
  void LockAssignedProcessCpus();

  /// True when `LockAssignedProcessCpus` found the process confined.
  [[nodiscard]] bool ProcessCpusAreLocked() noexcept;
} // namespace moho
