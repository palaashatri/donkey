// requested: hexplace_t__prev
// resolved: hexplace_t__prev @ 10011f8f0


ulonglong hexplace_t__prev(longlong param_1,longlong *param_2)

{
  int iVar1;
  ulonglong uVar2;
  
                    /* 0x11f8f0  886  hexplace_t__prev */
  uVar2 = func_0x00010007e420(*(undefined8 *)(param_1 + 0x18));
  if ((uVar2 == 0xffffffffffffffff) || (uVar2 == *(ulonglong *)(param_1 + 0x18))) {
    return uVar2 & 0xffffffffffffff00;
  }
  iVar1 = (**(code **)(*param_2 + 0x40))(param_2);
  if (iVar1 == -1) {
    iVar1 = (**(code **)(*param_2 + 0x48))(param_2,uVar2);
  }
  uVar2 = (longlong)-iVar1 & uVar2;
  *(ulonglong *)(param_1 + 0x18) = uVar2;
  *(ulonglong *)(param_1 + 0x10) = uVar2;
  return CONCAT71((int7)(uVar2 >> 8),1);
}

