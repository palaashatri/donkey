// requested: unregister_custom_refinfo
// resolved: unregister_custom_refinfo @ 10009e2b0


ulonglong unregister_custom_refinfo(uint param_1)

{
  longlong lVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  
                    /* 0x9e2b0  1833  unregister_custom_refinfo */
  lVar1 = *(longlong *)(**(ulonglong **)(lRam0000000101fddb40 + 0x668) + 0x620);
  param_1 = param_1 & 0xffffffbf;
  uVar3 = **(ulonglong **)(lRam0000000101fddb40 + 0x668);
  if ((0 < (int)param_1) &&
     (uVar2 = (ulonglong)(int)param_1, uVar3 = uVar2, uVar2 < *(ulonglong *)(lVar1 + 0x68))) {
    lVar1 = *(longlong *)(lVar1 + 0x60);
    uVar3 = uVar2 * 2;
    if (*(longlong *)(lVar1 + uVar2 * 0x10) != 0) {
      *(undefined8 *)(lVar1 + (ulonglong)param_1 * 0x10) = 0;
      return CONCAT71((int7)((ulonglong)param_1 * 2 >> 8),1);
    }
  }
  return uVar3 & 0xffffffffffffff00;
}

