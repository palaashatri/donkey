// requested: get_default_encoding_idx
// resolved: get_default_encoding_idx @ 1001d51e0


undefined4 get_default_encoding_idx(int param_1)

{
  longlong lVar1;
  
                    /* 0x1d51e0  569  get_default_encoding_idx */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x618);
  if (param_1 == 1) {
    return *(undefined4 *)(lVar1 + 0x20);
  }
  if (param_1 == 2) {
    return *(undefined4 *)(lVar1 + 0x24);
  }
  if (param_1 == 4) {
    return *(undefined4 *)(lVar1 + 0x28);
  }
  return 0;
}

