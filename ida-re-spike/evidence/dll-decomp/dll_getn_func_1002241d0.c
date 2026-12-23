// requested: getn_func
// resolved: getn_func @ 1002241d0


ulonglong * getn_func(ulonglong param_1)

{
  longlong *plVar1;
  ulonglong *puVar2;
  ulonglong uVar3;
  longlong *plVar4;
  longlong *plVar5;
  ulonglong *puVar6;
  
                    /* 0x2241d0  853  getn_func */
  plVar4 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if (*(ulonglong *)(*(longlong *)(*plVar4 + 0x630) + 0x20) <= param_1) {
    return (ulonglong *)0x0;
  }
  puVar6 = (ulonglong *)
           FUN_10013ab00(plVar4 + 0xb1,
                         *(undefined8 *)
                          (*(longlong *)(*(longlong *)(*plVar4 + 0x630) + 0x18) + param_1 * 0x10));
  if ((puVar6 == (ulonglong *)0x0) || (((uint)puVar6[2] >> 0xf & 1) == 0)) {
    return puVar6;
  }
  uVar3 = puVar6[3];
  if (plVar4[0xb5] == 0) {
    return (ulonglong *)0x0;
  }
  plVar5 = (longlong *)FUN_1001ca270();
  plVar1 = (longlong *)plVar4[0xb5];
  puVar6 = (ulonglong *)0x0;
  if (((plVar5 != (longlong *)(plVar1[1] * 0x10 + *plVar1)) &&
      (puVar2 = (ulonglong *)*plVar5, *puVar2 <= uVar3)) && (uVar3 < puVar2[1])) {
    FUN_10013bf70(plVar1 + 8,plVar4 + 0xb1);
    puVar6 = puVar2;
  }
  return puVar6;
}

