// requested: simpleline_place_t__adjust
// resolved: simpleline_place_t__adjust @ 10011d750


void simpleline_place_t__adjust(longlong param_1,longlong param_2)

{
                    /* 0x11d750  1717  simpleline_place_t__adjust */
  if (*(ulonglong *)(param_2 + 8) <= (ulonglong)*(uint *)(param_1 + 0x10)) {
    *(undefined4 *)(param_1 + 0x10) = 0;
    *(undefined4 *)(param_1 + 8) = 0;
  }
  return;
}

