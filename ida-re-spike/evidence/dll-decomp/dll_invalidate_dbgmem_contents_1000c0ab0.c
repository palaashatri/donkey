// requested: invalidate_dbgmem_contents
// resolved: invalidate_dbgmem_contents @ 1000c0ab0


void invalidate_dbgmem_contents(ulonglong param_1,longlong param_2)

{
  ulonglong uVar1;
  char cVar2;
  ulonglong uVar3;
  longlong *plVar4;
  longlong *plVar5;
  longlong *plVar6;
  undefined8 uVar7;
  longlong *plVar8;
  longlong *plVar9;
  longlong *plVar10;
  longlong lVar11;
  longlong *plVar12;
  
                    /* 0xc0ab0  969  invalidate_dbgmem_contents */
  plVar8 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  plVar4 = plVar8 + 0x5b;
  plVar10 = (longlong *)*plVar4;
  if (param_1 == 0xffffffffffffffff) {
    FUN_100060eb0(plVar4,plVar4,plVar10[1]);
    plVar10[1] = (longlong)plVar10;
    *plVar10 = (longlong)plVar10;
    plVar10[2] = (longlong)plVar10;
    plVar8[0x5c] = 0;
  }
  else if ((longlong *)*plVar10 != plVar10) {
    plVar10 = (longlong *)*plVar10;
    do {
      if ((param_2 + -1 + param_1 < (ulonglong)plVar10[4]) ||
         ((plVar10[4] - 1U) + (longlong)*(short *)((longlong)plVar10 + 0x42) < param_1)) {
        plVar9 = (longlong *)plVar10[2];
        if (*(char *)((longlong)plVar9 + 0x19) == '\0') {
          cVar2 = *(char *)(*plVar9 + 0x19);
          plVar10 = (longlong *)*plVar9;
          while (cVar2 == '\0') {
            cVar2 = *(char *)(*plVar10 + 0x19);
            plVar9 = plVar10;
            plVar10 = (longlong *)*plVar10;
          }
        }
        else {
          cVar2 = *(char *)(plVar10[1] + 0x19);
          plVar12 = (longlong *)plVar10[1];
          while ((plVar9 = plVar12, cVar2 == '\0' && (plVar10 == (longlong *)plVar9[2]))) {
            cVar2 = *(char *)(plVar9[1] + 0x19);
            plVar12 = (longlong *)plVar9[1];
            plVar10 = plVar9;
          }
        }
      }
      else {
        plVar9 = (longlong *)plVar10[2];
        if (*(char *)((longlong)plVar9 + 0x19) == '\0') {
          cVar2 = *(char *)(*plVar9 + 0x19);
          plVar12 = (longlong *)*plVar9;
          while (cVar2 == '\0') {
            cVar2 = *(char *)(*plVar12 + 0x19);
            plVar9 = plVar12;
            plVar12 = (longlong *)*plVar12;
          }
        }
        else {
          cVar2 = *(char *)(plVar10[1] + 0x19);
          plVar5 = (longlong *)plVar10[1];
          plVar12 = plVar10;
          while ((plVar9 = plVar5, cVar2 == '\0' && (plVar12 == (longlong *)plVar9[2]))) {
            cVar2 = *(char *)(plVar9[1] + 0x19);
            plVar5 = (longlong *)plVar9[1];
            plVar12 = plVar9;
          }
        }
        lVar11 = FUN_10002ac30(plVar4,plVar10);
        if (*(longlong *)(lVar11 + 0x28) != 0) {
          *(undefined8 *)(lVar11 + 0x30) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar11 + 0x28) = 0;
          *(undefined8 *)(lVar11 + 0x38) = 0;
        }
        func_0x0001015ef9d4(lVar11,0x48);
      }
      plVar10 = plVar9;
    } while (plVar9 != (longlong *)*plVar4);
  }
  plVar8[100] = -1;
  uVar1 = param_1 + param_2;
  plVar4 = *(longlong **)(*plVar8 + 0x6e0);
  if (plVar4[1] == 0) {
    return;
  }
  if (param_1 != 0xffffffffffffffff) {
    plVar10 = (longlong *)*plVar4;
    plVar8 = (longlong *)plVar10[1];
    if (uVar1 != 0xffffffffffffffff) {
      cVar2 = *(char *)((longlong)plVar8 + 0x19);
      plVar9 = plVar10;
      while (cVar2 == '\0') {
        if ((ulonglong)plVar8[4] < param_1) {
          plVar12 = plVar8 + 2;
          plVar8 = plVar9;
        }
        else {
          plVar12 = plVar8;
        }
        plVar9 = plVar8;
        plVar8 = (longlong *)*plVar12;
        cVar2 = *(char *)(*plVar12 + 0x19);
      }
      if (plVar9 == plVar10) {
        return;
      }
      do {
        uVar3 = plVar9[4];
        if (uVar1 <= uVar3 - plVar9[5]) {
          return;
        }
        if ((uVar1 < uVar3) && (0x1000 < uVar3 - uVar1)) {
          plVar9[5] = uVar3 - uVar1;
          plVar10 = (longlong *)plVar9[2];
          if (*(char *)((longlong)plVar10 + 0x19) == '\0') {
            cVar2 = *(char *)(*plVar10 + 0x19);
            plVar9 = plVar10;
            plVar10 = (longlong *)*plVar10;
            while (cVar2 == '\0') {
              cVar2 = *(char *)(*plVar10 + 0x19);
              plVar9 = plVar10;
              plVar10 = (longlong *)*plVar10;
            }
          }
          else {
            cVar2 = *(char *)(plVar9[1] + 0x19);
            plVar8 = (longlong *)plVar9[1];
            plVar10 = plVar9;
            while ((plVar9 = plVar8, cVar2 == '\0' && (plVar10 == (longlong *)plVar9[2]))) {
              cVar2 = *(char *)(plVar9[1] + 0x19);
              plVar8 = (longlong *)plVar9[1];
              plVar10 = plVar9;
            }
          }
        }
        else {
          plVar9 = (longlong *)FUN_10002abc0(plVar4,plVar9);
        }
      } while (plVar9 != (longlong *)*plVar4);
      return;
    }
    cVar2 = *(char *)((longlong)plVar8 + 0x19);
    plVar9 = plVar10;
    while (cVar2 == '\0') {
      if ((ulonglong)plVar8[4] < param_1) {
        plVar12 = plVar8 + 2;
        plVar8 = plVar9;
      }
      else {
        plVar12 = plVar8;
      }
      plVar9 = plVar8;
      plVar8 = (longlong *)*plVar12;
      cVar2 = *(char *)(*plVar12 + 0x19);
    }
    if ((plVar9 != (longlong *)*plVar10) || (*(char *)((longlong)plVar10 + 0x19) == '\0')) {
      if (plVar9 == plVar10) {
        return;
      }
      do {
        plVar8 = (longlong *)plVar9[2];
        if (*(char *)((longlong)plVar8 + 0x19) == '\0') {
          cVar2 = *(char *)(*plVar8 + 0x19);
          plVar12 = plVar8;
          plVar5 = (longlong *)*plVar8;
          while (cVar2 == '\0') {
            cVar2 = *(char *)(*plVar5 + 0x19);
            plVar12 = plVar5;
            plVar5 = (longlong *)*plVar5;
          }
          plVar8 = (longlong *)*plVar8;
          cVar2 = *(char *)((longlong)plVar8 + 0x19);
          while (cVar2 == '\0') {
            plVar8 = (longlong *)*plVar8;
            cVar2 = *(char *)((longlong)plVar8 + 0x19);
          }
        }
        else {
          plVar8 = (longlong *)plVar9[1];
          cVar2 = *(char *)((longlong)plVar8 + 0x19);
          plVar5 = plVar9;
          while ((plVar12 = plVar8, cVar2 == '\0' && (plVar5 == (longlong *)plVar12[2]))) {
            cVar2 = *(char *)(plVar12[1] + 0x19);
            plVar8 = (longlong *)plVar12[1];
            plVar5 = plVar12;
          }
          plVar8 = (longlong *)plVar9[1];
          cVar2 = *(char *)((longlong)plVar8 + 0x19);
          plVar5 = plVar9;
          while ((plVar6 = plVar8, cVar2 == '\0' && (plVar5 == (longlong *)plVar6[2]))) {
            cVar2 = *(char *)(plVar6[1] + 0x19);
            plVar8 = (longlong *)plVar6[1];
            plVar5 = plVar6;
          }
        }
        uVar7 = FUN_10002ac30(plVar4,plVar9);
        func_0x0001015ef9d4(uVar7,0x30);
        plVar9 = plVar12;
      } while (plVar12 != plVar10);
      return;
    }
  }
  FUN_10002b6f0();
  return;
}

