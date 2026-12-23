// requested: getseg
// resolved: getseg @ 100084630


ulonglong * getseg(ulonglong param_1)

{
  longlong lVar1;
  longlong *plVar2;
  ulonglong *puVar3;
  longlong *plVar4;
  ulonglong *puVar5;
  
                    /* 0x84630  858  getseg */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(longlong *)(lVar1 + 0x558) == 0) {
    return (ulonglong *)0x0;
  }
  plVar4 = (longlong *)FUN_1001ca270();
  plVar2 = *(longlong **)(lVar1 + 0x558);
  puVar5 = (ulonglong *)0x0;
  if (((plVar4 != (longlong *)(plVar2[1] * 0x10 + *plVar2)) &&
      (puVar3 = (ulonglong *)*plVar4, *puVar3 <= param_1)) && (param_1 < puVar3[1])) {
    FUN_10013bf70(plVar2 + 8,lVar1 + 0x538);
    puVar5 = puVar3;
  }
  return puVar5;
}

