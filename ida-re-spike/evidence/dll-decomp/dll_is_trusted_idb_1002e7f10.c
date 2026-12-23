// requested: is_trusted_idb
// resolved: is_trusted_idb @ 1002e7f10


bool is_trusted_idb(void)

{
  int iVar1;
  
                    /* 0x2e7f10  1032  is_trusted_idb */
  if (*(longlong *)(*(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x708) + 0x668) + 0x160) ==
      0) {
    return true;
  }
  iVar1 = FUN_1002e78b0(*(longlong **)(lRam0000000101fddb40 + 0x708));
  return iVar1 == 1;
}

