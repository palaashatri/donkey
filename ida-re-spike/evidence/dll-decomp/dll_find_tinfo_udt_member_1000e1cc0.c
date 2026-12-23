// requested: find_tinfo_udt_member
// resolved: find_tinfo_udt_member @ 1000e1cc0


ulonglong find_tinfo_udt_member(longlong *param_1,ulonglong param_2,uint param_3)

{
  longlong *plVar1;
  undefined8 uVar2;
  longlong *plVar3;
  code *pcVar4;
  uint uVar5;
  char cVar6;
  uint uVar7;
  int iVar8;
  undefined8 *puVar9;
  longlong lVar10;
  ulonglong uVar11;
  uint auStackX_20 [2];
  longlong lStack_f8;
  undefined *puStack_f0;
  longlong lStack_e8;
  ulonglong uStack_e0;
  undefined8 uStack_d8;
  ulonglong uStack_d0;
  longlong alStack_c8 [14];
  undefined8 uStack_58;
  undefined4 uStack_50;
  ulonglong uStack_48;
  undefined1 uStack_40;
  
                    /* 0xe1cc0  471  find_tinfo_udt_member */
  plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  auStackX_20[0] = param_3;
  puVar9 = (undefined8 *)FUN_1000d3410(*(undefined8 *)(*plVar3 + 0x700),param_2);
  if (puVar9 == (undefined8 *)0x0) {
    return 0xffffffff;
  }
  plVar1 = (longlong *)*puVar9;
  uVar7 = FUN_1000c7330(plVar3,param_1,&lStack_f8,auStackX_20,plVar1);
  uVar11 = (ulonglong)(int)uVar7;
  if (uVar7 == 0xffffffff) goto code_r0x0001000d077f;
  FUN_1000c5bc0(param_1,*plVar1 + uVar11 * 0x90);
  uVar5 = auStackX_20[0];
  if ((((*(byte *)((longlong)param_1 + 0x84) & 0x20) == 0) || ((auStackX_20[0] & 0xf) != 0)) ||
     ((auStackX_20[0] >> 0x1c & 1) == 0)) goto code_r0x0001000d077f;
  alStack_c8[1] = 0;
  alStack_c8[2] = 0;
  alStack_c8[3] = 0;
  alStack_c8[4] = 0;
  alStack_c8[5] = 0;
  alStack_c8[6] = 0;
  alStack_c8[7] = 0;
  alStack_c8[8] = 0;
  alStack_c8[9] = 0;
  uStack_58 = 1;
  uStack_50 = 0xffffffff;
  uStack_48 = 0;
  uStack_40 = 0;
  lStack_f8 = lStack_f8 - *param_1;
  plVar3 = param_1 + 8;
  alStack_c8[0] = lStack_f8;
  iVar8 = FUN_1000d0400(*(undefined8 *)(lRam0000000101fddb40 + 0x668),alStack_c8,*plVar3,
                        auStackX_20[0] | 0x80000000);
  if (((iVar8 == -1) || ((uStack_48 & 0x10000000000) == 0)) || (alStack_c8[0] != lStack_f8)) {
code_r0x0001000d06f1:
    lVar10 = alStack_c8[8];
    if (alStack_c8[8] != 0) {
      puVar9 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
      alStack_c8[8] = 0;
      if (0xff < (ulonglong)lVar10) {
        uVar11 = (ulonglong)lVar10 >> 9;
        if ((uVar11 < (ulonglong)puVar9[0xb]) &&
           (lVar10 = *(longlong *)(puVar9[10] + uVar11 * 8), lVar10 != 0)) {
          if ((*(int *)(lVar10 + 0x40) == 0) && (*(int *)(puVar9 + 8) == 0)) {
            if (under_debugger != '\0') {
              pcVar4 = (code *)swi(3);
              uVar11 = (*pcVar4)();
              return uVar11;
            }
            interr(0x36e);
code_r0x0001000d07c0:
            if (under_debugger != '\0') {
              pcVar4 = (code *)swi(3);
              uVar11 = (*pcVar4)();
              return uVar11;
            }
            interr(0x396);
            goto code_r0x0001000d07d5;
          }
          uVar2 = *puVar9;
          iVar8 = *(int *)(lVar10 + 0x40) + -1;
          *(int *)(lVar10 + 0x40) = iVar8;
          if (iVar8 == 0) {
            FUN_1000dbc70(lVar10,uVar2);
          }
        }
        else if ((*(char *)((longlong)puVar9 + 0x46) == '\0') && (*(int *)(puVar9 + 8) == 0))
        goto code_r0x0001000d07ea;
      }
    }
    if (alStack_c8[5] != 0) {
      alStack_c8[6] = 0;
      func_0x0001003afc60();
      alStack_c8[5] = 0;
      alStack_c8[7] = 0;
    }
    if (alStack_c8[2] != 0) {
      alStack_c8[3] = 0;
      func_0x0001003afc60();
    }
    uVar11 = (ulonglong)uVar7;
code_r0x0001000d077f:
    return uVar11 & 0xffffffff;
  }
  FUN_1000c5bc0(param_1,alStack_c8);
  *param_1 = *param_1 + *(longlong *)(*plVar1 + uVar11 * 0x90);
  if ((int)uVar5 < 0) goto code_r0x0001000d06f1;
  uVar2 = *(undefined8 *)puVar9[4];
  puStack_f0 = &UNK_1019969c0;
  uStack_e0 = 0;
  uStack_d8 = 0;
  uStack_d0 = 0;
  lStack_e8 = *param_1;
  if (0xff < param_2) {
    lVar10 = FUN_1000d2390(*(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x700),
                           param_2);
    *(int *)(lVar10 + 0x40) = *(int *)(lVar10 + 0x40) + 1;
  }
  uStack_d0 = param_2;
  cVar6 = FUN_1000d09f0(plVar3,0,uVar2,&puStack_f0,*param_1,plVar3,1);
  if (cVar6 != '\0') {
    FUN_1000cd770(plVar3,plVar3,0,10);
  }
  uVar11 = uStack_d0;
  if (uStack_d0 == 0) {
code_r0x0001000d0666:
    uVar11 = uStack_e0;
    if (uStack_e0 == 0) goto code_r0x0001000d06f1;
    puVar9 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
    uStack_e0 = 0;
    if (uVar11 < 0x100) goto code_r0x0001000d06f1;
    uVar11 = uVar11 >> 9;
    if ((uVar11 < (ulonglong)puVar9[0xb]) &&
       (lVar10 = *(longlong *)(puVar9[10] + uVar11 * 8), lVar10 != 0)) {
      if ((*(int *)(lVar10 + 0x40) == 0) && (*(int *)(puVar9 + 8) == 0)) goto code_r0x0001000d0814;
      uVar2 = *puVar9;
      iVar8 = *(int *)(lVar10 + 0x40) + -1;
      *(int *)(lVar10 + 0x40) = iVar8;
      if (iVar8 == 0) {
        FUN_1000dbc70(lVar10,uVar2);
      }
      goto code_r0x0001000d06f1;
    }
    if ((*(char *)((longlong)puVar9 + 0x46) != '\0') || (*(int *)(puVar9 + 8) != 0))
    goto code_r0x0001000d06f1;
code_r0x0001000d07d5:
    if (under_debugger != '\0') {
      pcVar4 = (code *)swi(3);
      uVar11 = (*pcVar4)();
      return uVar11;
    }
    interr(0x396);
code_r0x0001000d07ea:
    if (under_debugger != '\0') {
      pcVar4 = (code *)swi(3);
      uVar11 = (*pcVar4)();
      return uVar11;
    }
    interr(0x396);
  }
  else {
    puVar9 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
    uStack_d0 = 0;
    if (uVar11 < 0x100) goto code_r0x0001000d0666;
    uVar11 = uVar11 >> 9;
    if (((ulonglong)puVar9[0xb] <= uVar11) ||
       (lVar10 = *(longlong *)(puVar9[10] + uVar11 * 8), lVar10 == 0)) {
      if ((*(char *)((longlong)puVar9 + 0x46) != '\0') || (*(int *)(puVar9 + 8) != 0))
      goto code_r0x0001000d0666;
      goto code_r0x0001000d07c0;
    }
    if ((*(int *)(lVar10 + 0x40) != 0) || (*(int *)(puVar9 + 8) != 0)) {
      uVar2 = *puVar9;
      iVar8 = *(int *)(lVar10 + 0x40) + -1;
      *(int *)(lVar10 + 0x40) = iVar8;
      if (iVar8 == 0) {
        FUN_1000dbc70(lVar10,uVar2);
      }
      goto code_r0x0001000d0666;
    }
  }
  if (under_debugger != '\0') {
    pcVar4 = (code *)swi(3);
    uVar11 = (*pcVar4)();
    return uVar11;
  }
  interr(0x36e);
code_r0x0001000d0814:
  if (under_debugger == '\0') {
    interr(0x36e);
    pcVar4 = (code *)swi(3);
    uVar11 = (*pcVar4)();
    return uVar11;
  }
  pcVar4 = (code *)swi(3);
  uVar11 = (*pcVar4)();
  return uVar11;
}

