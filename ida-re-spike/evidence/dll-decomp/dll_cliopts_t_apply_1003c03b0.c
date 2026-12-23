// requested: cliopts_t_apply
// resolved: cliopts_t_apply @ 1003c03b0


ulonglong cliopts_t_apply(undefined8 *param_1,int param_2,longlong *param_3,undefined8 param_4)

{
  char cVar1;
  int iVar2;
  code *pcVar3;
  int iVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  char *pcVar8;
  char *pcVar9;
  ulonglong uVar10;
  longlong *plVar11;
  int iVar12;
  
                    /* 0x3c03b0  179  cliopts_t_apply */
  lVar6 = *param_3;
  if ((lVar6 == 0) || (lVar5 = func_0x0001015f0e20(lVar6), lVar5 == 0)) {
    param_1[4] = 0;
    iVar4 = param_2;
  }
  else {
    FUN_10002b4d0(param_1 + 3,lVar6,lVar5);
    iVar4 = param_2;
  }
  do {
    iVar12 = iVar4;
    plVar11 = param_3;
    iVar4 = iVar12;
    if ((iVar12 < 2) || (pcVar9 = (char *)plVar11[1], (*pcVar9 - 0x2dU & 0xfd) != 0))
    goto code_r0x0001003c050a;
    cVar1 = pcVar9[1];
    uVar7 = param_1[1];
    if (cVar1 == '-') {
      uVar10 = 0;
      if (uVar7 != 0) {
        pcVar8 = (char *)*param_1;
        do {
          if ((*(longlong *)(pcVar8 + 8) != 0) &&
             (iVar4 = func_0x0001015f0e32(*(longlong *)(pcVar8 + 8),pcVar9 + 2), iVar4 == 0))
          goto code_r0x0001003c0483;
          uVar10 = uVar10 + 1;
          pcVar8 = pcVar8 + 0x28;
        } while (uVar10 < uVar7);
      }
    }
    else {
      uVar10 = 0;
      if (uVar7 != 0) {
        pcVar8 = (char *)*param_1;
        do {
          if (*pcVar8 == cVar1) goto code_r0x0001003c0483;
          uVar10 = uVar10 + 1;
          pcVar8 = pcVar8 + 0x28;
        } while (uVar10 < uVar7);
      }
    }
    pcVar8 = (char *)0x0;
code_r0x0001003c0483:
    if (pcVar8 == (char *)0x0) {
      if (*(char *)(param_1 + 10) == '\0') {
        return 0;
      }
code_r0x0001003c0531:
      FUN_1003c0000(param_1,1);
      pcVar3 = (code *)swi(3);
      uVar7 = (*pcVar3)();
      return uVar7;
    }
    pcVar9 = pcVar9 + 2;
    if (cVar1 == '-') {
      lVar6 = func_0x0001015f0e20(*(undefined8 *)(pcVar8 + 8));
      pcVar9 = pcVar9 + lVar6;
    }
    iVar2 = *(int *)(pcVar8 + 0x20);
    param_3 = plVar11 + 1;
    iVar4 = iVar12 + -1;
    if (iVar2 == -1) {
      (**(code **)(pcVar8 + 0x18))(iVar4,param_3,param_4);
code_r0x0001003c050a:
      return (ulonglong)(uint)(param_2 - iVar4);
    }
    if (iVar2 == 0) {
      (**(code **)(pcVar8 + 0x18))(0,param_4);
    }
    else if (iVar2 == 1) {
      if (*pcVar9 == '\0') {
        if (iVar4 < 2) goto code_r0x0001003c0531;
        pcVar9 = (char *)plVar11[2];
        param_3 = plVar11 + 2;
        iVar4 = iVar12 + -2;
      }
      (**(code **)(pcVar8 + 0x18))(pcVar9,param_4);
    }
  } while( true );
}

