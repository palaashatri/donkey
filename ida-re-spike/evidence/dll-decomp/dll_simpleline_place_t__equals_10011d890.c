// requested: simpleline_place_t__equals
// resolved: simpleline_place_t__equals @ 10011d890


ulonglong simpleline_place_t__equals(longlong param_1,longlong param_2)

{
                    /* 0x11d890  1726  simpleline_place_t__equals */
  if (*(uint *)(param_1 + 0x10) < *(uint *)(param_2 + 0x10)) {
    return 0xffffff00;
  }
  return (ulonglong)(*(uint *)(param_1 + 0x10) <= *(uint *)(param_2 + 0x10));
}

