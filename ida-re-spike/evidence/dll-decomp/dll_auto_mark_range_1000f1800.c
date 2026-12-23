// requested: auto_mark_range
// resolved: auto_mark_range @ 1000f1800


void auto_mark_range(ulonglong param_1,ulonglong param_2,int param_3)

{
  undefined8 uVar1;
  longlong *plVar2;
  int iVar3;
  uint uVar4;
  ulonglong uVar5;
  longlong lVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  
                    /* 0xf1800  75  auto_mark_range */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar5 = func_0x000100131b40();
  if ((((uVar5 & 2) == 0) && (param_1 != 0xffffffffffffffff)) &&
     (param_1 <= *(ulonglong *)(plVar2[3] + 0x10))) {
    uVar5 = 0x100000000;
    if (*(int *)(plVar2[3] + 0x18) == 8) {
      uVar5 = 0xffffffffffffffff;
    }
    if (uVar5 < param_2) {
      param_2 = uVar5;
    }
    uVar1 = *(undefined8 *)(*plVar2 + 0x5e0);
    iVar3 = FUN_1000eebf0(param_3);
    uVar5 = (ulonglong)iVar3;
    uVar4 = getinf(10);
    if ((*(uint *)(&UNK_101997370 + uVar5 * 4) & uVar4) != 0) {
      uVar9 = param_1;
      if (param_2 < param_1) {
        uVar9 = param_2;
        param_2 = param_1;
      }
      uVar8 = 0xfffffffffffffffe;
      if (param_2 != 0xffffffffffffffff) {
        uVar8 = param_2;
      }
      if (uVar9 != uVar8) {
        if ((((*(byte *)(plVar2[2] + 0xc) & 8) != 0) && (uVar9 + 1 == uVar8)) &&
           ((param_3 == 0x14 || ((param_3 == 0x1e || (param_3 == 0x23)))))) {
          uVar9 = uVar9 & 0xfffffffffffffffe;
          uVar8 = uVar9 + 1;
        }
        if (param_3 == 10) {
          FUN_1000ed520(plVar2,uVar9,uVar8);
        }
        else if (param_3 == 0x14) {
          uVar4 = FUN_10006d8f0(plVar2,uVar9,4);
          if ((uVar4 & 0x600) == 0x600) {
            return;
          }
          uVar4 = func_0x00010007c440(uVar9);
          if ((uVar4 >> 0x1c & 1) != 0) {
            return;
          }
          if (*(int *)(*(longlong *)(*plVar2 + 0x5e0) + 0x70) == 0x19) {
            uVar5 = 2;
          }
        }
        else if (param_3 == 0x1e) {
          uVar7 = FUN_10006d8f0(plVar2,uVar9,4);
          if ((uVar7 >> 0x1c & 1) != 0 && ((uint)uVar7 & 0x600) == 0x600) {
            return;
          }
          uVar4 = func_0x00010007c440(uVar9);
          if ((uVar4 >> 0x1d & 1) != 0) {
            return;
          }
          uVar4 = func_0x00010007c440(uVar9);
          if ((uVar4 >> 0x1c & 1) != 0) {
            return;
          }
        }
        else if ((param_3 == 0x23) && (lVar6 = FUN_10013ab00(plVar2 + 0xb1,uVar9), lVar6 != 0)) {
          return;
        }
        FUN_1000ef140(uVar1,uVar5 & 0xffffffff,uVar9,uVar8);
      }
    }
  }
  return;
}

