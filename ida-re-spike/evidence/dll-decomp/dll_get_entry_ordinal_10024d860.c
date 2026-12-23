// requested: get_entry_ordinal
// resolved: get_entry_ordinal @ 10024d860


/* WARNING: Removing unreachable block (ram,0x00010036781f) */
/* WARNING: Removing unreachable block (ram,0x00010036782b) */
/* WARNING: Removing unreachable block (ram,0x000100367841) */

ulonglong get_entry_ordinal(longlong param_1)

{
  longlong *plVar1;
  ushort *puVar2;
  longlong lVar3;
  ulonglong uVar4;
  longlong lVar5;
  
                    /* 0x24d860  591  get_entry_ordinal */
  lVar5 = (*(longlong **)(lRam0000000101fddb40 + 0x668))[0xf8];
  plVar1 = *(longlong **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6a8);
  if (lVar5 == -1) {
    return 0;
  }
  FUN_100367aa0(plVar1,lVar5,0x49,param_1 + 1,1);
  lVar5 = plVar1[1];
  if (lVar5 == 0) {
    lVar5 = *plVar1;
  }
  puVar2 = (ushort *)FUN_101608c50(lVar5,(longlong)plVar1 + 0x35);
  if ((puVar2 == (ushort *)0x0) || (lVar3 = (longlong)puVar2 + (ulonglong)*puVar2 + 2, lVar3 == 0))
  {
    uVar4 = 0;
  }
  else if ((*(byte *)(lVar5 + 0x1760) & 2) == 0) {
    uVar4 = *(ulonglong *)(lVar3 + 2);
  }
  else {
    uVar4 = (ulonglong)*(uint *)(lVar3 + 2);
  }
  return uVar4;
}

