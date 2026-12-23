// requested: simpleline_place_t__next
// resolved: simpleline_place_t__next @ 10011da90


longlong simpleline_place_t__next(longlong param_1,longlong param_2)

{
  uint uVar1;
  
                    /* 0x11da90  1732  simpleline_place_t__next */
  uVar1 = *(uint *)(param_1 + 0x10);
  if ((ulonglong)uVar1 < *(ulonglong *)(param_2 + 8)) {
    *(uint *)(param_1 + 0x10) = uVar1 + 1;
    return CONCAT71((uint7)(uint3)(uVar1 + 1 >> 8),1);
  }
  return (ulonglong)(uint3)(uVar1 >> 8) << 8;
}

