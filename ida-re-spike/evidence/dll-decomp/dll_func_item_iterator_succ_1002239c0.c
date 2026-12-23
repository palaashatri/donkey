// requested: func_item_iterator_succ
// resolved: func_item_iterator_succ @ 1002239c0


undefined8 func_item_iterator_succ(undefined8 *param_1,code *param_2,undefined8 param_3)

{
  undefined4 uVar1;
  undefined8 uVar2;
  char cVar3;
  longlong lVar4;
  ulonglong *puVar5;
  undefined8 uVar6;
  int iVar7;
  ulonglong *puVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  undefined8 *puVar11;
  
                    /* 0x2239c0  506  func_item_iterator_succ */
  uVar2 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  FUN_10021f660(uVar2,*param_1,1);
  uVar9 = param_1[4];
  uVar1 = *(undefined4 *)(param_1 + 1);
  uVar10 = uVar9;
  do {
    puVar11 = (undefined8 *)*param_1;
    if (puVar11 == (undefined8 *)0x0) {
      puVar11 = param_1 + 2;
    }
    else {
      iVar7 = *(int *)(param_1 + 1);
      if ((-1 < iVar7) && (iVar7 < *(int *)(puVar11 + 0x10))) {
        puVar11 = (undefined8 *)((longlong)iVar7 * 0x10 + puVar11[0x11]);
      }
    }
    lVar4 = FUN_100073da0(uVar2,uVar10,puVar11[1],param_2,param_3);
    if (lVar4 != -1) {
      param_1[4] = lVar4;
      return 1;
    }
    puVar5 = (ulonglong *)*param_1;
    if (puVar5 == (ulonglong *)0x0) {
code_r0x00010021af76:
      uVar10 = 0xffffffffffffffff;
    }
    else {
      do {
        iVar7 = *(int *)(param_1 + 1) + 1;
        if ((int)puVar5[0x10] <= iVar7) goto code_r0x00010021af76;
        *(int *)(param_1 + 1) = iVar7;
        if ((iVar7 < 0) || ((int)puVar5[0x10] <= iVar7)) {
          puVar8 = puVar5;
        }
        else {
          puVar8 = (ulonglong *)((longlong)iVar7 * 0x10 + puVar5[0x11]);
        }
      } while (puVar8[1] <= uVar9);
      if (puVar5 == (ulonglong *)0x0) {
        uVar10 = param_1[2];
      }
      else if ((iVar7 < 0) || ((int)puVar5[0x10] <= iVar7)) {
        uVar10 = *puVar5;
      }
      else {
        uVar10 = *(ulonglong *)((longlong)iVar7 * 0x10 + puVar5[0x11]);
      }
    }
    if ((uVar9 < *puVar5) && (*puVar5 < uVar10)) {
      *(undefined4 *)(param_1 + 1) = 0xffffffff;
      if (puVar5 == (ulonglong *)0x0) {
        puVar5 = param_1 + 2;
      }
      uVar9 = *puVar5;
      uVar10 = uVar9;
    }
    if (uVar10 == 0xffffffffffffffff) {
      *(undefined4 *)(param_1 + 1) = uVar1;
      return 0;
    }
    if (param_2 == (code *)0x0) break;
    uVar6 = FUN_10006d8f0(uVar2,uVar10,1);
    cVar3 = (*param_2)(uVar6,param_3);
  } while (cVar3 == '\0');
  param_1[4] = uVar10;
  return 1;
}

