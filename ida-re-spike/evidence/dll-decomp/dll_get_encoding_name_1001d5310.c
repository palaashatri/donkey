// requested: get_encoding_name
// resolved: get_encoding_name @ 1001d5310


undefined * get_encoding_name(int param_1)

{
  longlong lVar1;
  ulonglong uVar2;
  
                    /* 0x1d5310  586  get_encoding_name */
  if (0 < param_1) {
    uVar2 = (ulonglong)param_1;
    if (uVar2 < *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x618) + 0x10)) {
      lVar1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x618) + 8);
      if (*(longlong *)(lVar1 + 8 + uVar2 * 0x18) == 0) {
        return &UNK_10198c24b;
      }
      return *(undefined **)(lVar1 + uVar2 * 0x18);
    }
  }
  return (undefined *)0x0;
}

