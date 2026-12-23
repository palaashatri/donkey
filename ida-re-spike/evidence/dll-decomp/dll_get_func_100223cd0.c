// requested: get_func
// resolved: get_func @ 100223cd0


ulonglong * get_func(undefined8 param_1)

{
  longlong *plVar1;
  ulonglong *puVar2;
  longlong lVar3;
  ulonglong uVar4;
  longlong *plVar5;
  ulonglong *puVar6;
  
                    /* 0x223cd0  632  get_func */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  puVar6 = (ulonglong *)FUN_10013ab00(lVar3 + 0x588,param_1);
  if ((puVar6 == (ulonglong *)0x0) || (((uint)puVar6[2] >> 0xf & 1) == 0)) {
    return puVar6;
  }
  uVar4 = puVar6[3];
  if (*(longlong *)(lVar3 + 0x5a8) == 0) {
    return (ulonglong *)0x0;
  }
  plVar5 = (longlong *)FUN_1001ca270();
  plVar1 = *(longlong **)(lVar3 + 0x5a8);
  puVar6 = (ulonglong *)0x0;
  if (((plVar5 != (longlong *)(plVar1[1] * 0x10 + *plVar1)) &&
      (puVar2 = (ulonglong *)*plVar5, *puVar2 <= uVar4)) && (uVar4 < puVar2[1])) {
    FUN_10013bf70(plVar1 + 8,lVar3 + 0x588);
    puVar6 = puVar2;
  }
  return puVar6;
}

