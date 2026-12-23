// requested: netnode_is_available
// resolved: netnode_is_available @ 100367770


longlong netnode_is_available(void)

{
  longlong lVar1;
  uint7 uVar2;
  
                    /* 0x367770  1184  netnode_is_available */
  lVar1 = **(longlong **)(lRam0000000101fddb40 + 0x6a8);
  uVar2 = (uint7)((ulonglong)lVar1 >> 8);
  if ((lVar1 == 0) || (*(char *)(lVar1 + 0x16ac) == '\0')) {
    return (ulonglong)uVar2 << 8;
  }
  return CONCAT71(uVar2,1);
}

