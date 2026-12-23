// requested: netnode_hashval_long
// resolved: netnode_hashval_long @ 100364270


ulonglong netnode_hashval_long(longlong param_1,longlong param_2,undefined1 param_3)

{
  longlong *plVar1;
  ushort *puVar2;
  longlong lVar3;
  longlong lVar4;
  
                    /* 0x364270  1182  netnode_hashval_long */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if ((param_1 != -1) && (param_2 != 0)) {
    FUN_100370ab0(plVar1,param_1,param_3,param_2,1);
    lVar4 = plVar1[1];
    if (lVar4 == 0) {
      lVar4 = *plVar1;
    }
    puVar2 = (ushort *)FUN_101608c50(lVar4,(longlong)plVar1 + 0x35);
    if ((puVar2 != (ushort *)0x0) && (lVar3 = (longlong)puVar2 + (ulonglong)*puVar2 + 2, lVar3 != 0)
       ) {
      if ((*(byte *)(lVar4 + 0x1760) & 2) == 0) {
        return *(ulonglong *)(lVar3 + 2);
      }
      return (ulonglong)*(uint *)(lVar3 + 2);
    }
  }
  return 0;
}

