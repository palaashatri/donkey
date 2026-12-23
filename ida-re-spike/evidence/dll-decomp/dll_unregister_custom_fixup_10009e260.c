// requested: unregister_custom_fixup
// resolved: unregister_custom_fixup @ 10009e260


ulonglong unregister_custom_fixup(ushort param_1)

{
  longlong lVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  
                    /* 0x9e260  1832  unregister_custom_fixup */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
  uVar2 = (ulonglong)param_1;
  if ((short)param_1 < 0) {
    uVar2 = (ulonglong)(param_1 & 0xffff7fff);
    if ((((param_1 & 0x7fff) != 0) &&
        (uVar3 = (ulonglong)(param_1 & 0xffff7fff), uVar3 < *(ulonglong *)(lVar1 + 0x18))) &&
       (uVar2 = *(ulonglong *)(lVar1 + 0x10), *(longlong *)(uVar2 + uVar3 * 0x10) != 0)) {
      *(undefined8 *)(uVar2 + uVar3 * 0x10) = 0;
      return CONCAT71((int7)(uVar2 >> 8),1);
    }
  }
  return uVar2 & 0xffffffffffffff00;
}

