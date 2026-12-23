// requested: netnode_charval_idx8
// resolved: netnode_charval_idx8 @ 100363ec0


ulonglong netnode_charval_idx8(longlong param_1,undefined1 param_2,uint param_3)

{
  longlong *plVar1;
  ushort *puVar2;
  longlong lVar3;
  ulonglong uVar4;
  longlong lVar5;
  
                    /* 0x363ec0  1164  netnode_charval_idx8 */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return 0;
  }
  FUN_100367aa0(plVar1,param_1,param_3 | 0x1800,param_2,1);
  lVar5 = plVar1[1];
  if (lVar5 == 0) {
    lVar5 = *plVar1;
  }
  puVar2 = (ushort *)FUN_101608c50(lVar5,(longlong)plVar1 + 0x35);
  if ((puVar2 == (ushort *)0x0) || (lVar3 = (longlong)puVar2 + (ulonglong)*puVar2 + 2, lVar3 == 0))
  {
    uVar4 = -(ulonglong)((param_3 & 0x200) != 0);
  }
  else {
    if (((param_3 | 0x1800) >> 0xc & 1) != 0) {
      return (ulonglong)*(byte *)(lVar3 + 2);
    }
    if ((*(byte *)(lVar5 + 0x1760) & 2) == 0) {
      uVar4 = *(ulonglong *)(lVar3 + 2);
    }
    else {
      uVar4 = (ulonglong)*(uint *)(lVar3 + 2);
    }
    if (((param_3 & 0x200) != 0) && (pcRam0000000101fe5b30 != (code *)0x0)) {
                    /* WARNING: Could not recover jumptable at 0x00010036783e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      uVar4 = (*pcRam0000000101fe5b30)(uVar4 - 1);
      return uVar4;
    }
  }
  return uVar4;
}

