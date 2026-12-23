// requested: sort_til
// resolved: sort_til @ 100285c10


undefined8 sort_til(longlong param_1)

{
  int iVar1;
  int iVar2;
  
                    /* 0x285c10  1741  sort_til */
  if (param_1 == 0) {
    param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
  }
  iVar1 = FUN_1002838b0(*(undefined8 *)(param_1 + 0x38));
  if (-1 < iVar1) {
    iVar2 = FUN_1002838b0(*(undefined8 *)(param_1 + 0x40));
    if (-1 < iVar2) {
      if ((iVar1 != 0) || (iVar2 != 0)) {
        *(uint *)(param_1 + 0x20) = *(uint *)(param_1 + 0x20) | 0x40;
      }
      return 1;
    }
  }
  return 0;
}

