// requested: hexplace_t__next
// resolved: hexplace_t__next @ 10011f850


ulonglong hexplace_t__next(longlong param_1,longlong *param_2)

{
  longlong lVar1;
  int iVar2;
  ulonglong uVar3;
  
                    /* 0x11f850  884  hexplace_t__next */
  lVar1 = *(longlong *)(param_1 + 0x18);
  uVar3 = (**(code **)(*param_2 + 0x48))(param_2,lVar1);
  if (*(ulonglong *)(param_1 + 0x18) <= (ulonglong)(lVar1 + -1 + (longlong)(int)uVar3)) {
    uVar3 = next_addr();
    if (uVar3 != 0xffffffffffffffff) {
      iVar2 = (**(code **)(*param_2 + 0x40))(param_2);
      if (iVar2 == -1) {
        iVar2 = (**(code **)(*param_2 + 0x48))(param_2,uVar3);
      }
      uVar3 = (longlong)-iVar2 & uVar3;
      *(ulonglong *)(param_1 + 0x18) = uVar3;
      *(ulonglong *)(param_1 + 0x10) = uVar3;
      return CONCAT71((int7)(uVar3 >> 8),1);
    }
  }
  return uVar3 & 0xffffffffffffff00;
}

