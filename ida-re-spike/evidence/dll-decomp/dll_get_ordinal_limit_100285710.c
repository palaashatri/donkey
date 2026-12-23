// requested: get_ordinal_limit
// resolved: get_ordinal_limit @ 100285710


int get_ordinal_limit(longlong param_1)

{
  longlong lVar1;
  int iVar2;
  
                    /* 0x285710  730  get_ordinal_limit */
  if (param_1 == 0) {
    param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
  }
  lVar1 = *(longlong *)(param_1 + 0x40);
  if ((lVar1 == 0) || ((*(byte *)(lVar1 + 8) & 2) == 0)) {
    return -1;
  }
  iVar2 = *(int *)(lVar1 + 0x30);
  if (iVar2 == 1) {
    iVar2 = 0;
  }
  return iVar2;
}

