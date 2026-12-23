// requested: lock_segm
// resolved: lock_segm @ 100084760


ulonglong lock_segm(undefined8 *param_1,char param_2)

{
  longlong lVar1;
  longlong *plVar2;
  code *pcVar3;
  uint uVar4;
  longlong lVar5;
  ulonglong uVar6;
  
                    /* 0x84760  1096  lock_segm */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_2 != '\0') {
    plVar2 = *(longlong **)(lVar1 + 0x558);
    if (plVar2 != (longlong *)0x0) {
      if (param_1 == (undefined8 *)0x0) {
        lVar5 = plVar2[1] * 0x10 + *plVar2;
      }
      else {
        lVar5 = FUN_1001ca270(plVar2,*param_1);
      }
      plVar2 = *(longlong **)(lVar1 + 0x558);
      if (lVar5 != plVar2[1] * 0x10 + *plVar2) {
        FUN_10013bf70(plVar2 + 8,lVar1 + 0x538,param_1);
        uVar4 = *(uint *)(lVar5 + 8);
        *(uint *)(lVar5 + 8) = uVar4 + 1;
        return (ulonglong)uVar4;
      }
    }
    return 0xffffffff;
  }
  plVar2 = *(longlong **)(lVar1 + 0x558);
  if (plVar2 != (longlong *)0x0) {
    if (param_1 == (undefined8 *)0x0) {
      lVar5 = plVar2[1] * 0x10 + *plVar2;
    }
    else {
      lVar5 = FUN_1001ca270(plVar2,*param_1);
    }
    if (lVar5 != (*(longlong **)(lVar1 + 0x558))[1] * 0x10 + **(longlong **)(lVar1 + 0x558)) {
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

