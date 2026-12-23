// requested: get_fchunk
// resolved: get_fchunk @ 100223c60


ulonglong * get_fchunk(ulonglong param_1)

{
  longlong *plVar1;
  ulonglong *puVar2;
  longlong lVar3;
  longlong *plVar4;
  ulonglong *puVar5;
  
                    /* 0x223c60  600  get_fchunk */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(longlong *)(lVar3 + 0x5a8) == 0) {
    return (ulonglong *)0x0;
  }
  plVar4 = (longlong *)FUN_1001ca270();
  plVar1 = *(longlong **)(lVar3 + 0x5a8);
  puVar5 = (ulonglong *)0x0;
  if (((plVar4 != (longlong *)(plVar1[1] * 0x10 + *plVar1)) &&
      (puVar2 = (ulonglong *)*plVar4, *puVar2 <= param_1)) && (param_1 < puVar2[1])) {
    FUN_10013bf70(plVar1 + 8,lVar3 + 0x588);
    puVar5 = puVar2;
  }
  return puVar5;
}

