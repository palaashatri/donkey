// requested: simpleline_place_t__deserialize
// resolved: simpleline_place_t__deserialize @ 10011d800


undefined4 simpleline_place_t__deserialize(longlong param_1,ulonglong *param_2,ulonglong param_3)

{
  undefined4 uVar1;
  
                    /* 0x11d800  1723  simpleline_place_t__deserialize */
  if (*param_2 < param_3) {
    uVar1 = unpack_dd(param_2,param_3);
    *(undefined4 *)(param_1 + 8) = uVar1;
    if (*param_2 < param_3) {
      uVar1 = unpack_dd(param_2,param_3);
      *(undefined4 *)(param_1 + 0x10) = uVar1;
      return 1;
    }
  }
  return 0;
}

