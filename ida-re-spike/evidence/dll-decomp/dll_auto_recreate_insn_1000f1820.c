// requested: auto_recreate_insn
// resolved: auto_recreate_insn @ 1000f1820


undefined4 auto_recreate_insn(ulonglong param_1)

{
  longlong *plVar1;
  longlong *plVar2;
  undefined8 uVar3;
  uint uVar4;
  int iVar5;
  undefined4 uVar6;
  ulonglong uVar7;
  longlong lVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  undefined4 auStackX_8 [2];
  
                    /* 0xf1820  76  auto_recreate_insn */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  auStackX_8[0] = 0x14;
  FUN_1000eae10(*(longlong *)(*plVar1 + 0x5e0) + 0x70,auStackX_8,0x76);
  uVar4 = FUN_10006d8f0(plVar1,param_1,4);
  if ((uVar4 & 0x600) == 0x600) {
    auStackX_8[0] = 0x28;
    FUN_1000eae10(*(longlong *)(*plVar1 + 0x5e0) + 0x70,auStackX_8,0x76);
    FUN_1000b4290(plVar1,param_1);
  }
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar7 = func_0x000100131b40();
  if ((((uVar7 & 2) == 0) && (param_1 != 0xffffffffffffffff)) &&
     (lVar8 = plVar2[3], param_1 <= *(ulonglong *)(lVar8 + 0x10))) {
    uVar7 = 0x100000000;
    if (*(int *)(lVar8 + 0x18) == 8) {
      uVar7 = 0xffffffffffffffff;
    }
    uVar9 = param_1 + 1;
    if (uVar7 < param_1 + 1) {
      uVar9 = uVar7;
    }
    uVar3 = *(undefined8 *)(*plVar2 + 0x5e0);
    iVar5 = FUN_1000eebf0(0x28);
    uVar4 = getinf(10);
    if ((*(uint *)(&UNK_101997370 + (longlong)iVar5 * 4) & uVar4) != 0) {
      uVar7 = param_1;
      if (uVar9 < param_1) {
        uVar7 = uVar9;
        uVar9 = param_1;
      }
      uVar10 = 0xfffffffffffffffe;
      if (uVar9 != 0xffffffffffffffff) {
        uVar10 = uVar9;
      }
      if (uVar7 != uVar10) {
        FUN_1000ef140(uVar3,iVar5,uVar7);
      }
    }
  }
  forget_problem(0xd,param_1);
  lVar8 = FUN_10021b5c0(plVar1,param_1);
  if ((lVar8 != 0) && ((*(ulonglong *)(lVar8 + 0x10) >> 10 & 1) != 0)) {
    *(ulonglong *)(lVar8 + 0x10) = *(ulonglong *)(lVar8 + 0x10) & 0xfffffffffffffbff;
    FUN_1002220a0(plVar1,lVar8,0);
  }
  uVar6 = FUN_1000b6a80(plVar1,param_1,0);
  if (*(int *)(*(longlong *)(*plVar1 + 0x5e0) + 0x70) == 0x28) {
    FUN_1000b2800(plVar1);
  }
  auStackX_8[0] = 0;
  FUN_1000eae10(*(longlong *)(*plVar1 + 0x5e0) + 0x70,auStackX_8,0x76);
  return uVar6;
}

