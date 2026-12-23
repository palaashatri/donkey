// requested: lock_func_range
// resolved: lock_func_range @ 1002242a0


ulonglong lock_func_range(undefined8 *param_1,char param_2)

{
  longlong *plVar1;
  longlong lVar2;
  code *pcVar3;
  uint uVar4;
  longlong lVar5;
  ulonglong uVar6;
  
                    /* 0x2242a0  1095  lock_func_range */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_2 != '\0') {
    plVar1 = *(longlong **)(lVar2 + 0x5a8);
    if (plVar1 != (longlong *)0x0) {
      if (param_1 == (undefined8 *)0x0) {
        lVar5 = plVar1[1] * 0x10 + *plVar1;
      }
      else {
        lVar5 = FUN_1001ca270(plVar1,*param_1);
      }
      plVar1 = *(longlong **)(lVar2 + 0x5a8);
      if (lVar5 != plVar1[1] * 0x10 + *plVar1) {
        FUN_10013bf70(plVar1 + 8,lVar2 + 0x588,param_1);
        uVar4 = *(uint *)(lVar5 + 8);
        *(uint *)(lVar5 + 8) = uVar4 + 1;
        return (ulonglong)uVar4;
      }
    }
    return 0xffffffff;
  }
  plVar1 = *(longlong **)(lVar2 + 0x5a8);
  if (plVar1 != (longlong *)0x0) {
    if (param_1 == (undefined8 *)0x0) {
      lVar5 = plVar1[1] * 0x10 + *plVar1;
    }
    else {
      lVar5 = FUN_1001ca270(plVar1,*param_1);
    }
    if (lVar5 != (*(longlong **)(lVar2 + 0x5a8))[1] * 0x10 + **(longlong **)(lVar2 + 0x5a8)) {
      if (*(int *)(lVar5 + 8) != 0) {
        uVar4 = *(int *)(lVar5 + 8) - 1;
        *(uint *)(lVar5 + 8) = uVar4;
        return (ulonglong)uVar4;
      }
      if (under_debugger == '\0') {
        interr(0x28);
        pcVar3 = (code *)swi(3);
        uVar6 = (*pcVar3)();
        return uVar6;
      }
      pcVar3 = (code *)swi(3);
      uVar6 = (*pcVar3)();
      return uVar6;
    }
  }
  return 0xffffffff;
}

