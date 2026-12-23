// requested: get_fixup
// resolved: get_fixup @ 10009dcb0


longlong get_fixup(longlong *param_1,ulonglong param_2)

{
  char cVar1;
  longlong *plVar2;
  longlong lVar3;
  longlong *plVar4;
  uint7 uVar5;
  longlong *plVar6;
  
                    /* 0x9dcb0  618  get_fixup */
  plVar2 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 2000);
  plVar4 = (longlong *)plVar2[1];
  cVar1 = *(char *)((longlong)plVar4 + 0x19);
  plVar6 = plVar2;
  while (cVar1 == '\0') {
    if ((ulonglong)plVar4[4] < param_2) {
      plVar4 = plVar4 + 2;
    }
    else {
      plVar6 = plVar4;
    }
    plVar4 = (longlong *)*plVar4;
    cVar1 = *(char *)((longlong)plVar4 + 0x19);
  }
  uVar5 = (uint7)((ulonglong)plVar4 >> 8);
  if (((*(char *)((longlong)plVar6 + 0x19) != '\0') || (param_2 < (ulonglong)plVar6[4])) ||
     (plVar6 == plVar2)) {
    return (ulonglong)uVar5 << 8;
  }
  if (param_1 != (longlong *)0x0) {
    lVar3 = plVar6[6];
    *param_1 = plVar6[5];
    param_1[1] = lVar3;
    lVar3 = plVar6[8];
    param_1[2] = plVar6[7];
    param_1[3] = lVar3;
    param_1[4] = plVar6[9];
  }
  return CONCAT71(uVar5,1);
}

