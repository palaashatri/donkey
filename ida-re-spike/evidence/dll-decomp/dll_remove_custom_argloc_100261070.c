// requested: remove_custom_argloc
// resolved: remove_custom_argloc @ 100261070


ulonglong remove_custom_argloc(int param_1)

{
  longlong lVar1;
  longlong lVar2;
  longlong lVar3;
  
                    /* 0x261070  1558  remove_custom_argloc */
  lVar1 = *(longlong *)(uRam0000000101fddb40 + 0x668);
  if (*(ulonglong *)(lVar1 + 0x8e0) <= (ulonglong)(param_1 - 7)) {
    return uRam0000000101fddb40 & 0xffffffffffffff00;
  }
  lVar3 = *(longlong *)(lVar1 + 0x8d8);
  *(undefined8 *)(lVar3 + -0x38 + (longlong)param_1 * 8) = 0;
  lVar2 = *(longlong *)(lVar1 + 0x8e0);
  while ((lVar2 != 0 &&
         (lVar3 = *(longlong *)(lVar1 + 0x8d8),
         *(longlong *)(lVar3 + -8 + *(longlong *)(lVar1 + 0x8e0) * 8) == 0))) {
    lVar3 = lVar2;
    if (lVar2 != 0) {
      lVar3 = lVar2 + -1;
      *(longlong *)(lVar1 + 0x8e0) = lVar3;
      lVar2 = lVar3;
    }
  }
  return CONCAT71((int7)((ulonglong)lVar3 >> 8),1);
}

