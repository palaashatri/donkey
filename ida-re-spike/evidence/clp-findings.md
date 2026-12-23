# clp64.dll - findings (@clp)

**File:** `C:\Program Files\IDA Professional 9.3\clp64.dll` (3,138,048 bytes, PE32+ x86-64, ImageBase 0x180000000, TimeDateStamp 1764126501 = 2025-11-26)

## Identity

clp64.dll is **not** an IDA/Hex-Rays-authored constraint-logic engine. It is a stock build of
**COIN-OR CLP (Coin Linear Programming) 1.17.10**, the open-source simplex/barrier LP solver,
with its C API exported. Evidence:

- Version string `1.17.10` in .rdata (RVA 0x2ae388).
- Debug directory PDB path: `C:\Users\user\Desktop\1.17.10\build\x64_win_vc_opt\clp64.pdb`.
- Source paths in strings: `C:\Users\user\Desktop\1.17.10\src\Clp/ClpSimplexDual.cpp`,
  `...\src\CoinUtils/CoinLpIO.cpp`.
- RTTI type names for the COIN/Clp class hierarchy (`ClpSimplex`-family objectives, `ClpPackedMatrix`,
  `ClpCholeskyDense`, `ClpDualRowSteepest`, `ClpPrimalColumnSteepest`, `ClpPresolve`, `ClpNode`,
  `CoinPresolve*`, `CoinWarmStart*`, ...).
- Imports are only the MSVC/UCRT runtime (see below); no IDA-specific or Hex-Rays-specific imports.

So IDA merely ships the third-party CLP library (an LP solver the decompiler/optimizer chain can use);
the DLL itself is COIN-OR code compiled with MSVC x64.

## Imports - does clp64 use Z3? **No.**

Imported DLLs (PE import directory, no delay imports):

- `MSVCP140.dll` (C++ std library: iostream/cerr/cout machinery)
- `KERNEL32.dll` (process/thread/SRW-lock/TLS startup)
- `VCRUNTIME140.dll`, `VCRUNTIME140_1.dll` (MSVC C++ runtime, exception handlers)
- UCRT API sets: `api-ms-win-crt-math`, `-string`, `-stdio`, `-runtime`, `-heap`, `-time`,
  `-filesystem`, `-convert`, `-locale`, `-environment`

There is **no import of `libz3.dll`** (or any Z3 symbol), even though `libz3.dll` (16.5 MB)
sits next to `clp64.dll` in the IDA install directory. A byte scan finds no Z3 strings either:
the apparent `z3`/`Z3` hits are x86 instruction bytes (`jz +3`), and the only `IDA` word match is
inside code bytes. So `clp64.dll` does not use Z3; libz3.dll must be a separate dependency of a
different IDA component.

## Export inventory (179 exports, C ABI, no name mangling, no forwarders)

All 179 exports are `extern "C"` wrappers (COIN's `Clp_C_Interface` over the C++ `ClpSimplex`/`ClpModel`
classes, plus `ClpSolve` presolve-options API). Every export points into .text (RVA range 0x101e-0x72f2),
each name at a unique address. Full grouped inventory:

#### Presolve / solve-options API (ClpSolve C++ class) (36)

`ClpSolve_delete` @0x2d3d, `ClpSolve_doDoubleton` @0x4769, `ClpSolve_doDual` @0x138e, `ClpSolve_doDupcol` @0x3a6c, `ClpSolve_doDuprow` @0x6df7, `ClpSolve_doForcing` @0x1a2d, `ClpSolve_doImpliedFree` @0x31ac, `ClpSolve_doSingleton` @0x61e5, `ClpSolve_doSingletonColumn` @0x603c, `ClpSolve_doTighten` @0x600f, `ClpSolve_doTripleton` @0x5795, `ClpSolve_getExtraInfo` @0x4723, `ClpSolve_getPresolvePasses` @0x3585, `ClpSolve_getPresolveType` @0x5830, `ClpSolve_getSolveType` @0x4a16, `ClpSolve_getSpecialOption` @0x34d6, `ClpSolve_infeasibleReturn` @0x1d93, `ClpSolve_new` @0x52db, `ClpSolve_presolveActions` @0x25c2, `ClpSolve_setDoDoubleton` @0x6429, `ClpSolve_setDoDual` @0x1b95, `ClpSolve_setDoDupcol` @0x32c9, `ClpSolve_setDoDuprow` @0x1848, `ClpSolve_setDoForcing` @0x2d60, `ClpSolve_setDoImpliedFree` @0x4d59, `ClpSolve_setDoSingleton` @0x6177, `ClpSolve_setDoSingletonColumn` @0x2e4b, `ClpSolve_setDoTighten` @0x258b, `ClpSolve_setDoTripleton` @0x1726, `ClpSolve_setInfeasibleReturn` @0x5272, `ClpSolve_setPresolveActions` @0x1a91, `ClpSolve_setPresolveType` @0x67c1, `ClpSolve_setSolveType` @0x57bd, `ClpSolve_setSpecialOption` @0x5af6, `ClpSolve_setSubstitution` @0x2a54, `ClpSolve_substitution` @0x574f

#### Version (4)

`Clp_Version` @0x1d02, `Clp_VersionMajor` @0x19bf, `Clp_VersionMinor` @0x21bc, `Clp_VersionRelease` @0x522c

#### Model lifecycle, I/O and names (21)

`Clp_checkSolution` @0x2df6, `Clp_columnName` @0x4f93, `Clp_copyNames` @0x1997, `Clp_crash` @0x40ac, `Clp_deleteModel` @0x2db5, `Clp_dropNames` @0x6d2f, `Clp_idiot` @0x631b, `Clp_lengthNames` @0x59ed, `Clp_loadProblem` @0x314d, `Clp_newModel` @0x4886, `Clp_printModel` @0x4f02, `Clp_problemName` @0x3468, `Clp_readMps` @0x345e, `Clp_resize` @0x6fdc, `Clp_restoreModel` @0x2b53, `Clp_rowName` @0x3bc5, `Clp_saveModel` @0x3daf, `Clp_setColumnName` @0x168b, `Clp_setProblemName` @0x61f4, `Clp_setRowName` @0x1c08, `Clp_writeMps` @0x2d24

#### Solve drivers (10)

`Clp_algorithm` @0x4a48, `Clp_dual` @0x200e, `Clp_initialBarrierNoCrossSolve` @0x2f1d, `Clp_initialBarrierSolve` @0x70b8, `Clp_initialDualSolve` @0x181b, `Clp_initialPrimalSolve` @0x6839, `Clp_initialSolve` @0x128a, `Clp_initialSolveWithOptions` @0x6901, `Clp_primal` @0x504c, `Clp_setAlgorithm` @0x14ec

#### Status, feasibility and iteration counters (23)

`Clp_dualFeasible` @0x3c88, `Clp_getIterationCount` @0x498f, `Clp_hitMaximumIterations` @0x1c94, `Clp_isAbandoned` @0x6956, `Clp_isDualObjectiveLimitReached` @0x2cd4, `Clp_isIterationLimitReached` @0x47c3, `Clp_isPrimalObjectiveLimitReached` @0x539e, `Clp_isProvenDualInfeasible` @0x24c3, `Clp_isProvenOptimal` @0x5d2b, `Clp_isProvenPrimalInfeasible` @0x65be, `Clp_numberDualInfeasibilities` @0x1b63, `Clp_numberIterations` @0x3af3, `Clp_numberPrimalInfeasibilities` @0x5d99, `Clp_primalFeasible` @0x47e1, `Clp_secondaryStatus` @0x1c49, `Clp_setNumberIterations` @0x4af7, `Clp_setProblemStatus` @0x5ccc, `Clp_setSecondaryStatus` @0x2b26, `Clp_status` @0x6186, `Clp_statusArray` @0x101e, `Clp_statusExists` @0x6951, `Clp_sumDualInfeasibilities` @0x3c0b, `Clp_sumPrimalInfeasibilities` @0x360c

#### Solution vectors and rays (18)

`Clp_dualColumnSolution` @0x6e74, `Clp_dualRowSolution` @0x1c5d, `Clp_freeRay` @0x2f68, `Clp_getColSolution` @0x5835, `Clp_getColumnStatus` @0x4f39, `Clp_getObjValue` @0x11ea, `Clp_getReducedCost` @0x224d, `Clp_getRowActivity` @0x1a73, `Clp_getRowPrice` @0x411f, `Clp_getRowStatus` @0x28e2, `Clp_infeasibilityRay` @0x7009, `Clp_objectiveValue` @0x3e63, `Clp_primalColumnSolution` @0x1479, `Clp_primalRowSolution` @0x6352, `Clp_setColSolution` @0x1a1e, `Clp_setColumnStatus` @0x3ba7, `Clp_setRowStatus` @0x2400, `Clp_unboundedRay` @0x59d9

#### Matrix / model data access and modification (30)

`Clp_addColumns` @0x2f72, `Clp_addRows` @0x6271, `Clp_chgColumnLower` @0x3b2f, `Clp_chgColumnUpper` @0x4408, `Clp_chgObjCoefficients` @0x6dd9, `Clp_chgRowLower` @0x53a3, `Clp_chgRowUpper` @0x6d16, `Clp_columnLower` @0x1b40, `Clp_columnUpper` @0x6046, `Clp_deleteColumns` @0x5ff6, `Clp_deleteRows` @0x155a, `Clp_getColLower` @0x119f, `Clp_getColUpper` @0x6d48, `Clp_getElements` @0x1ed3, `Clp_getIndices` @0x4421, `Clp_getMatrixElement` @0x162c, `Clp_getNumCols` @0x5885, `Clp_getNumElements` @0x72f2, `Clp_getNumRows` @0x10c8, `Clp_getObjCoefficients` @0x14b0, `Clp_getRowLower` @0x3102, `Clp_getRowUpper` @0x362a, `Clp_getVectorLengths` @0x5718, `Clp_getVectorStarts` @0x3df5, `Clp_loadQuadraticObjective` @0x6aa5, `Clp_numberColumns` @0x5f5b, `Clp_numberRows` @0x639d, `Clp_objective` @0x150a, `Clp_rowLower` @0x4cfa, `Clp_rowUpper` @0x627b

#### Parameters and tolerances (27)

`Clp_dualBound` @0x3f62, `Clp_dualObjectiveLimit` @0x2149, `Clp_dualTolerance` @0x1da7, `Clp_getObjSense` @0x5cae, `Clp_getSmallElementValue` @0x261c, `Clp_infeasibilityCost` @0x2621, `Clp_logLevel` @0x5eb6, `Clp_maximumSeconds` @0x4c73, `Clp_objectiveOffset` @0x6f37, `Clp_optimizationDirection` @0x47dc, `Clp_perturbation` @0x35a3, `Clp_primalTolerance` @0x4a8e, `Clp_scaling` @0x3643, `Clp_scalingFlag` @0x6019, `Clp_setDualBound` @0x718a, `Clp_setDualObjectiveLimit` @0x6ded, `Clp_setDualTolerance` @0x643d, `Clp_setInfeasibilityCost` @0x4ce6, `Clp_setLogLevel` @0x43d6, `Clp_setMaximumIterations` @0x54e8, `Clp_setMaximumSeconds` @0x2437, `Clp_setObjSense` @0x46e2, `Clp_setObjectiveOffset` @0x3977, `Clp_setOptimizationDirection` @0x5f4c, `Clp_setPerturbation` @0x2270, `Clp_setPrimalTolerance` @0x1e1a, `Clp_setSmallElementValue` @0x4acf

#### Callbacks and user pointer (5)

`Clp_clearCallBack` @0x5a15, `Clp_getUserPointer` @0x4fac, `Clp_registerCallBack` @0x5321, `Clp_registerCallBack2` @0x371a, `Clp_setUserPointer` @0x50b5

#### Integer information (3)

`Clp_copyInIntegerInformation` @0x460b, `Clp_deleteIntegerInformation` @0x519b, `Clp_integerInformation` @0x6398

#### Warm-start status copying (1)

`Clp_copyinStatus` @0x40cf

#### Unprefixed export (anomaly) (1)

`maximumIterations` @0x16a9

## Decompiled core functions

Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\clp\clp-proj` (program `clp64.dll`,
x86:LE:64:default:windows). Logs: `zerg-work\clp\headless.log` / `headless2.log`; decompiled C files:
`zerg-work\clp\decomp\`. Five core exports plus the anomalous unprefixed export were decompiled.

**`Clp_newModel` @0x180004886** - allocates the 0x10-byte C handle and a 0x708-byte `ClpSimplex`,
constructs it, returns the handle:

```c
undefined8 * Clp_newModel(void)
{
  puVar1 = thunk_FUN_18028f3ec(0x10);          // Clp_Simplex { ClpSimplex* model_; handler* }
  lVar2 = thunk_FUN_18028f3ec(0x708);          // sizeof(ClpSimplex)
  uVar3 = 0;
  if (lVar2 != 0) uVar3 = thunk_FUN_1800cdf40(lVar2,0);  // ClpSimplex::ClpSimplex()
  *puVar1 = uVar3;                             // model_
  puVar1[1] = 0;                               // message handler
  return puVar1;
}
```

**`ClpSolve_new` @0x1800052db** - allocates the 0x50-byte `ClpSolve` options object, zero-fills it and
runs its constructor (`thunk_FUN_1801415f0`).

**`Clp_initialSolve` @0x18000128a** - one-line forwarder to the virtual solve driver:
`ClpSimplex::initialSolve()` (`thunk_FUN_18014dee0(*param_1)`).

**`Clp_loadProblem` @0x18000314d** - forwards the array-based LP definition (num cols/rows, column
and row bounds, objective, matrix starts/indices/values) to `ClpSimplex::loadProblem`
(`thunk_FUN_1800e6af0`).

**`Clp_readMps` @0x18000345e`** - forwards to `ClpSimplex::readMps(name, keepNames, ignoreErrors)`
(`thunk_FUN_1800eb190`), with the two int flags normalized to bool.

**`maximumIterations` @0x1800016a9** (the one unprefixed export) - a plain C getter that reads the
`maximumIterations_` member at offset 0x128 of the `ClpSimplex`:

```c
undefined4 maximumIterations(longlong *param_1)
{
  return *(undefined4 *)(*param_1 + 0x128);
}
```

So every `Clp_*` export is a thin `extern "C"` wrapper over a C++ `ClpSimplex`/`ClpModel` method;
`ClpSolve_*` wraps the `ClpSolve` presolve-options object.

## What the constraint engine exposes

`clp64.dll` exposes the complete **COIN-OR CLP 1.17.10 linear-programming solver** C API - an LP
optimizer, not a constraint-propagation / SAT / SMT engine:

- **Model construction and I/O:** `Clp_newModel`/`Clp_deleteModel`, `Clp_loadProblem`, `Clp_readMps`,
  `Clp_writeMps`, `Clp_saveModel`/`Clp_restoreModel`, row/column names, `Clp_printModel`,
  `Clp_checkSolution`.
- **Matrix editing:** add/delete rows and columns, change row/column bounds and objective
  coefficients, query the packed matrix (elements, indices, starts, lengths), bounds and objective.
- **Solve drivers:** primal and dual simplex (`Clp_primal`, `Clp_dual`, `Clp_initialPrimalSolve`,
  `Clp_initialDualSolve`), barrier (`Clp_initialBarrierSolve`, `Clp_initialBarrierNoCrossSolve`),
  automatic `Clp_initialSolve`, `Clp_initialSolveWithOptions` (takes the `ClpSolve` options object),
  `Clp_crash`/`Clp_idiot` starting bases, algorithm selection.
- **Presolve configuration (`ClpSolve_*`):** solve type, presolve type/passes, and per-action
  toggles for duplicated rows/columns, singletons (row and column), doubletons, tripletons,
  forcing, implied free, tightening, dual presolve, substitution - i.e. the classic CLP presolve
  action set.
- **Control parameters:** primal/dual tolerances, dual bound and objective limits, infeasibility
  cost, perturbation, scaling, log level, maximum iterations/seconds, objective offset/sense.
- **Results:** primal/dual column and row solutions, reduced costs, row prices/activities, objective
  value, unbounded/infeasibility rays, basis statuses, proven-optimal/infeasible flags, iteration
  counts and infeasibility sums.
- **Integration:** solver callbacks (`Clp_registerCallBack`, `Clp_registerCallBack2`,
  `Clp_clearCallBack`), user pointer, integer-marker information, warm-start status copying.

There is no constraint-store, propagation, conflict-analysis or proof-logging interface, and no
linkage to Z3 - the only "constraints" are LP rows with bounds, solved by simplex/barrier methods.
