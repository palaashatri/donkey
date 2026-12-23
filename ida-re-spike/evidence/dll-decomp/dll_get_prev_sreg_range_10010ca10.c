// requested: get_prev_sreg_range
// resolved: get_prev_sreg_range @ 10010ca10


bool get_prev_sreg_range(undefined8 *param_1,undefined8 param_2,int param_3)

{
  longlong lVar1;
  code *pcVar2;
  undefined8 uVar3;
  undefined1 uVar4;
  undefined8 *puVar5;
  ulonglong uVar6;
  longlong lVar7;
  
                    /* 0x10ca10  752  get_prev_sreg_range */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c8);
  if (*(char *)(lVar1 + 0x78) == '\0') {
    if (under_debugger == '\0') {
      interr(0x538);
      pcVar2 = (code *)swi(3);
      uVar4 = (*pcVar2)();
      return (bool)uVar4;
    }
    pcVar2 = (code *)swi(3);
    uVar4 = (*pcVar2)();
    return (bool)uVar4;
  }
  uVar6 = (ulonglong)(param_3 - *(int *)(*(longlong *)(lVar1 + 8) + 0x44));
  if (*(ulonglong *)(lVar1 + 0x28) <= uVar6) {
    if (under_debugger == '\0') {
      interr(0x537);
      pcVar2 = (code *)swi(3);
      uVar4 = (*pcVar2)();
      return (bool)uVar4;
    }
    pcVar2 = (code *)swi(3);
    uVar4 = (*pcVar2)();
    return (bool)uVar4;
  }
  lVar7 = uVar6 * 0x40;
  *(int *)(*(longlong *)(lVar1 + 0x20) + 0x38 + lVar7) = param_3;
  puVar5 = (undefined8 *)FUN_10010a060(*(longlong *)(lVar1 + 0x20) + lVar7,param_2);
  if ((puVar5 != (undefined8 *)0x0) && (param_1 != (undefined8 *)0x0)) {
    uVar3 = puVar5[1];
    *param_1 = *puVar5;
    param_1[1] = uVar3;
    uVar3 = puVar5[3];
    param_1[2] = puVar5[2];
    param_1[3] = uVar3;
  }
  return puVar5 != (undefined8 *)0x0;
}

