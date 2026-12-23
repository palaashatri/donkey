// requested: hexplace_t__ending
// resolved: hexplace_t__ending @ 10011e1e0


bool hexplace_t__ending(longlong param_1,longlong *param_2)

{
  int iVar1;
  longlong lVar2;
  
                    /* 0x11e1e0  876  hexplace_t__ending */
  lVar2 = *(longlong *)(param_1 + 0x18);
  iVar1 = (**(code **)(*param_2 + 0x48))(param_2,lVar2);
  if ((ulonglong)(lVar2 + -1 + (longlong)iVar1) < *(ulonglong *)(param_1 + 0x18)) {
    return true;
  }
  lVar2 = next_addr();
  return lVar2 == -1;
}

