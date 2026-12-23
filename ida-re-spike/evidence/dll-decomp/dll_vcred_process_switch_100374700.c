// requested: vcred_process_switch
// resolved: vcred_process_switch @ 100374700


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 vcred_process_switch(longlong param_1,char *param_2)

{
  char *pcVar1;
  char cVar2;
  code *pcVar3;
  longlong lVar4;
  longlong lVar5;
  longlong lVar6;
  undefined8 uVar7;
  longlong lStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x374700  1865  vcred_process_switch */
  if (*param_2 != '-') {
    if (*_UNK_101e2c108 == '\0') {
      interr(0xa87);
      pcVar3 = (code *)swi(3);
      uVar7 = (*pcVar3)();
      return uVar7;
    }
    pcVar3 = (code *)swi(3);
    uVar7 = (*pcVar3)();
    return uVar7;
  }
  if (param_2[1] == 's') {
    param_2 = param_2 + 2;
    if ((param_2 == (char *)0x0) || (lVar4 = func_0x0001015f0e20(param_2), lVar4 == 0)) {
      *(undefined8 *)(param_1 + 0xb8) = 0;
    }
    else {
      FUN_10002b4d0(param_1 + 0xb0,param_2,lVar4);
    }
    *(uint *)(param_1 + 0xa8) = *(uint *)(param_1 + 0xa8) | 0x100;
    return 1;
  }
  if (*param_2 != '-') {
    if (*_UNK_101e2c108 == '\0') {
      interr(0xac4);
      pcVar3 = (code *)swi(3);
      uVar7 = (*pcVar3)();
      return uVar7;
    }
    pcVar3 = (code *)swi(3);
    uVar7 = (*pcVar3)();
    return uVar7;
  }
  pcVar1 = param_2 + 2;
  cVar2 = param_2[1];
  if (cVar2 == 'P') {
    *(uint *)(param_1 + 0xa8) = *(uint *)(param_1 + 0xa8) | 0x402;
    lStack_28 = 0;
    lStack_20 = 0;
    uStack_18 = 0;
    if (pcVar1 != (char *)0x0) {
      lVar5 = func_0x0001015f0e20(pcVar1);
      lVar4 = lVar5 + 1;
      lVar6 = 0;
      if (lVar4 != 0) {
        lVar6 = qvector_reserve(&lStack_28,0,lVar4,1);
        lStack_28 = lVar6;
      }
      lStack_20 = lVar4;
      func_0x0001015f0dc6(lVar6,pcVar1,lVar5);
      *(undefined1 *)(lVar5 + lStack_28) = 0;
    }
    FUN_100373e90(param_1 + 0x58,&lStack_28,1);
  }
  else {
    if (cVar2 != 'h') {
      if (cVar2 == 'p') {
        param_1 = param_1 + 0x40;
        if ((pcVar1 != (char *)0x0) && (lVar4 = func_0x0001015f0e20(pcVar1), lVar4 != 0)) {
          FUN_10002b4d0(param_1,pcVar1,lVar4);
          return 1;
        }
      }
      else {
        if (cVar2 != 'u') {
          return 0;
        }
        param_1 = param_1 + 0x28;
        if ((pcVar1 != (char *)0x0) && (lVar4 = func_0x0001015f0e20(pcVar1), lVar4 != 0)) {
          FUN_10002b4d0(param_1,pcVar1,lVar4);
          return 1;
        }
      }
      *(undefined8 *)(param_1 + 8) = 0;
      return 1;
    }
    lStack_28 = 0;
    lStack_20 = 0;
    uStack_18 = 0;
    if (pcVar1 != (char *)0x0) {
      lVar5 = func_0x0001015f0e20(pcVar1);
      lVar4 = lVar5 + 1;
      lVar6 = 0;
      if (lVar4 != 0) {
        lVar6 = qvector_reserve(&lStack_28,0,lVar4,1);
        lStack_28 = lVar6;
      }
      lStack_20 = lVar4;
      func_0x0001015f0dc6(lVar6,pcVar1,lVar5);
      *(undefined1 *)(lStack_28 + lVar5) = 0;
    }
    FUN_100373e90(param_1 + 8,&lStack_28,1);
  }
  if (lStack_28 != 0) {
    lStack_20 = 0;
    qfree();
  }
  return 1;
}

