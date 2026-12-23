// requested: tiplace_t__print
// resolved: tiplace_t__print @ 1001278d0


void tiplace_t__print(longlong *param_1,longlong param_2,longlong *param_3)

{
  code *pcVar1;
  longlong lVar2;
  char cVar3;
  undefined8 uVar4;
  longlong *plVar5;
  ulonglong uVar6;
  undefined *puVar7;
  int aiStackX_8 [2];
  
                    /* 0x1278d0  1796  tiplace_t__print */
  lVar2 = param_1[2];
  uVar4 = FUN_100123470(*(undefined8 *)(lRam0000000101fddb40 + 0x658),param_3);
  plVar5 = (longlong *)FUN_1001232c0(uVar4,param_3,(int)lVar2,1);
  if (plVar5 == (longlong *)0x0) {
    FUN_10002cc20(param_2,&UNK_101999640,(int)param_1[2]);
    return;
  }
  cVar3 = (**(code **)(*param_3 + 0x48))(param_3);
  if (cVar3 != '\0') {
    FUN_10002b4d0(param_2,&UNK_101997434,2);
    if (param_1[3] == -2) {
      uVar6 = 0;
    }
    else if (param_1[3] == -1) {
      if (*plVar5 == 0) {
        if (under_debugger == '\0') {
          interr(0xb87);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      uVar6 = *(ulonglong *)(*plVar5 + 0x18);
    }
    else {
      uVar6 = (**(code **)(*param_1 + 0xb0))(param_1,param_3,0,0);
      uVar6 = uVar6 >> 3;
    }
    uVar4 = (**(code **)(*param_3 + 0x40))(param_3);
    FUN_100120880(param_2,uVar4,uVar6);
    return;
  }
  *(undefined8 *)(param_2 + 8) = 0;
  if ((*(byte *)(param_3 + 0xe) & 2) == 0) {
    FUN_10002cc20(param_2,&UNK_101999674,(int)param_1[2]);
  }
  if (plVar5[2] == 0) {
    puVar7 = &UNK_10198c24b;
  }
  else {
    puVar7 = (undefined *)plVar5[1];
    if (puVar7 == (undefined *)0x0) goto code_r0x000100127a04;
  }
  uVar4 = func_0x0001015f0e20(puVar7);
  FUN_10002b430(param_2,puVar7,uVar4);
code_r0x000100127a04:
  uVar6 = param_1[3];
  if ((uVar6 != 0xfffffffffffffffe) && (uVar6 != 0xffffffffffffffff)) {
    aiStackX_8[0] = -1;
    if (*(char *)((longlong)plVar5 + 100) == '\r') {
      uVar6 = (**(code **)(*param_1 + 0xb0))(param_1,param_3,0,aiStackX_8);
      uVar6 = uVar6 >> 3;
    }
    FUN_10002b590(param_2,&UNK_10199967c,uVar6);
    if (-1 < aiStackX_8[0]) {
      FUN_10002b590(param_2,&UNK_10198feb0);
    }
  }
  return;
}

