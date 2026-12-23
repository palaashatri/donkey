// requested: simpleline_place_t__compare2
// resolved: simpleline_place_t__compare @ 10011d7d0


ulonglong simpleline_place_t__compare(longlong param_1,longlong param_2)

{
                    /* 0x11d7d0  1720  simpleline_place_t__compare
                       0x11d7d0  1721  simpleline_place_t__compare2 */
  if (*(uint *)(param_1 + 0x10) < *(uint *)(param_2 + 0x10)) {
    return 0xffffffff;
  }
  return (ulonglong)(*(uint *)(param_2 + 0x10) < *(uint *)(param_1 + 0x10));
}

