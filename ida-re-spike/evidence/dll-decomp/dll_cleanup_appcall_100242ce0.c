// requested: cleanup_appcall
// resolved: cleanup_appcall @ 100242ce0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 cleanup_appcall(int param_1)

{
  longlong lVar1;
  int iVar2;
  undefined8 uVar3;
  int aiStackX_8 [8];
  
                    /* 0x242ce0  173  cleanup_appcall */
  lVar1 = lRam0000000101fddb40;
  aiStackX_8[0] = param_1;
  if (*(longlong *)(lRam0000000101fddb40 + 0x250) == 0) {
    uVar3 = func_0x0001003b4090(0x614);
    return uVar3;
  }
  if (param_1 == 0) {
    aiStackX_8[0] = (*_callui)(0x42b);
  }
  if ((*(ulonglong *)(*(longlong *)(lVar1 + 0x250) + 0x20) & 0x100000000000) != 0) {
    iVar2 = (*_callui)(0x453,aiStackX_8[0]);
    if (iVar2 < 1) {
      uVar3 = func_0x0001003b4090(0x5b);
      return uVar3;
    }
  }
  (*_callui)(0x43a,0,aiStackX_8,0xffff);
  return 0;
}

