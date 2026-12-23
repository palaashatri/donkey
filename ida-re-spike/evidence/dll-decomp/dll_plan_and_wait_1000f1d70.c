// requested: plan_and_wait
// resolved: plan_and_wait @ 1000f1d70


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 plan_and_wait(ulonglong param_1,ulonglong param_2,char param_3)

{
  longlong *plVar1;
  longlong *plVar2;
  longlong *plVar3;
  char cVar4;
  undefined4 uVar5;
  uint uVar6;
  int iVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  longlong lVar10;
  longlong *plVar11;
  undefined8 uVar12;
  ulonglong uVar13;
  undefined *puStack_40;
  longlong *plStack_38;
  undefined8 uStack_30;
  
                    /* 0xf1d70  1295  plan_and_wait */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar5 = FUN_1001da070(*plVar2,10);
  if (param_3 != '\0') {
    uVar6 = FUN_1001da070(*plVar2,10);
    FUN_1001dea50(*plVar2,10,uVar6 | 0x80000000);
  }
  puStack_40 = &UNK_101997650;
  plStack_38 = (longlong *)0x0;
  uStack_30 = 0;
  plStack_38 = (longlong *)FUN_1015ef998(0x28);
  *plStack_38 = (longlong)plStack_38;
  plStack_38[1] = (longlong)plStack_38;
  plStack_38[2] = (longlong)plStack_38;
  *(undefined2 *)(plStack_38 + 3) = 0x101;
  FUN_10013a880(plVar2 + 0xa7,param_1,param_2,&puStack_40);
  plVar11 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar8 = func_0x000100131b40();
  if ((((uVar8 & 2) == 0) && (param_1 != 0xffffffffffffffff)) &&
     (lVar10 = plVar11[3], param_1 <= *(ulonglong *)(lVar10 + 0x10))) {
    uVar8 = 0x100000000;
    if (*(int *)(lVar10 + 0x18) == 8) {
      uVar8 = 0xffffffffffffffff;
    }
    uVar9 = param_2;
    if (uVar8 < param_2) {
      uVar9 = uVar8;
    }
    uVar12 = *(undefined8 *)(*plVar11 + 0x5e0);
    iVar7 = FUN_1000eebf0(0x28);
    uVar6 = getinf(10);
    if ((*(uint *)(&UNK_101997370 + (longlong)iVar7 * 4) & uVar6) != 0) {
      uVar8 = uVar9;
      uVar13 = param_1;
      if (uVar9 < param_1) {
        uVar8 = param_1;
        uVar13 = uVar9;
      }
      uVar9 = 0xfffffffffffffffe;
      if (uVar8 != 0xffffffffffffffff) {
        uVar9 = uVar8;
      }
      if (uVar13 != uVar9) {
        FUN_1000ef140(uVar12,iVar7,uVar13);
      }
    }
  }
  uVar8 = 0x100000000;
  if (((param_3 != '\0') && (uVar9 = func_0x000100131b40(), (uVar9 & 2) == 0)) &&
     ((param_1 != 0xffffffffffffffff && (param_1 <= *(ulonglong *)(plVar2[3] + 0x10))))) {
    if (*(int *)(plVar2[3] + 0x18) == 8) {
      uVar8 = 0xffffffffffffffff;
    }
    uVar9 = param_2;
    if (uVar8 < param_2) {
      uVar9 = uVar8;
    }
    uVar12 = *(undefined8 *)(*plVar2 + 0x5e0);
    iVar7 = FUN_1000eebf0(200);
    uVar6 = getinf(10);
    if ((*(uint *)(&UNK_101997370 + (longlong)iVar7 * 4) & uVar6) != 0) {
      uVar8 = uVar9;
      uVar13 = param_1;
      if (uVar9 < param_1) {
        uVar8 = param_1;
        uVar13 = uVar9;
      }
      uVar9 = 0xfffffffffffffffe;
      if (uVar8 != 0xffffffffffffffff) {
        uVar9 = uVar8;
      }
      if (uVar13 != uVar9) {
        FUN_1000ef140(uVar12,iVar7,uVar13,uVar9);
      }
    }
  }
  FUN_100056c60(&UNK_101997660,param_1,param_2);
  uVar12 = 1;
  (*_callui)(0x19);
  cVar4 = FUN_1000eeda0(plVar2,param_1,param_2,3);
  do {
    if (cVar4 == '\0') {
code_r0x0001000efadb:
      (*_callui)(0x18,10,0,&callui);
      plVar11 = (longlong *)*plStack_38;
      if (plVar11 != plStack_38) {
        do {
          lVar10 = FUN_10013ab00(plVar2 + 0xa7,plVar11[4]);
          if (lVar10 != 0) {
            *(ushort *)(lVar10 + 0x2c) = *(ushort *)(lVar10 + 0x2c) & 0xffef;
            update_segm(lVar10);
          }
          plVar1 = (longlong *)plVar11[2];
          if (*(char *)((longlong)plVar1 + 0x19) == '\0') {
            cVar4 = *(char *)(*plVar1 + 0x19);
            plVar11 = plVar1;
            plVar1 = (longlong *)*plVar1;
            while (cVar4 == '\0') {
              cVar4 = *(char *)(*plVar1 + 0x19);
              plVar11 = plVar1;
              plVar1 = (longlong *)*plVar1;
            }
          }
          else {
            cVar4 = *(char *)(plVar11[1] + 0x19);
            plVar3 = (longlong *)plVar11[1];
            plVar1 = plVar11;
            while ((plVar11 = plVar3, cVar4 == '\0' && (plVar1 == (longlong *)plVar11[2]))) {
              cVar4 = *(char *)(plVar11[1] + 0x19);
              plVar3 = (longlong *)plVar11[1];
              plVar1 = plVar11;
            }
          }
        } while (plVar11 != plStack_38);
      }
      FUN_1001dea50(*plVar2,10,uVar5);
      FUN_100064250(&plStack_38);
      return uVar12;
    }
    cVar4 = (*_callui)(0x1b);
    if (cVar4 != '\0') {
      uVar12 = 0;
      goto code_r0x0001000efadb;
    }
    cVar4 = FUN_1000eeda0(plVar2,param_1,param_2,3);
  } while( true );
}

