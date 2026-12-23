// requested: func_tail_iterator_set
// resolved: func_tail_iterator_set @ 100223a90


ulonglong func_tail_iterator_set(longlong *param_1,ulonglong *param_2,ulonglong param_3)

{
  longlong lVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  char cVar5;
  undefined4 *puVar6;
  longlong lVar7;
  ulonglong uVar8;
  
                    /* 0x223a90  508  func_tail_iterator_set */
  lVar1 = *(longlong *)(uRam0000000101fddb40 + 0x668);
  if (param_1 == (longlong *)0x0) {
    return uRam0000000101fddb40 & 0xffffffffffffff00;
  }
  if (*param_1 != 0) {
    FUN_10013bc10(lVar1 + 0x588);
  }
  *param_1 = (longlong)param_2;
  *(undefined4 *)(param_1 + 1) = 0xffffffff;
  param_1[2] = 0;
  param_1[3] = -1;
  uVar8 = 0;
  cVar5 = FUN_10021f660(lVar1,param_2,1);
  if (cVar5 == '\0') {
    *param_1 = 0;
    puVar6 = (undefined4 *)FUN_10013ab00(lVar1 + 0x538,param_3);
    if (puVar6 != (undefined4 *)0x0) {
      uVar2 = puVar6[1];
      uVar3 = puVar6[2];
      uVar4 = puVar6[3];
      *(undefined4 *)(param_1 + 2) = *puVar6;
      *(undefined4 *)((longlong)param_1 + 0x14) = uVar2;
      *(undefined4 *)(param_1 + 3) = uVar3;
      *(undefined4 *)((longlong)param_1 + 0x1c) = uVar4;
    }
    goto code_r0x000100223b6d;
  }
  if (param_3 == 0xffffffffffffffff) {
    param_3 = *param_2;
code_r0x000100223b43:
    if (param_2[1] <= param_3) goto code_r0x000100223b49;
  }
  else {
    if (*param_2 <= param_3) goto code_r0x000100223b43;
code_r0x000100223b49:
    lVar7 = FUN_10021a110(lVar1,param_2,param_3);
    if (lVar7 == 0) goto code_r0x000100223b6d;
    *(int *)(param_1 + 1) = (int)((longlong)(lVar7 - param_2[0x11]) >> 4);
  }
  uVar8 = 1;
code_r0x000100223b6d:
  if (*param_1 != 0) {
    FUN_10013af10(lVar1 + 0x588);
  }
  return uVar8;
}

