// requested: segm_adjust_ea
// resolved: segm_adjust_ea @ 1000847d0


ulonglong segm_adjust_ea(longlong param_1,ulonglong param_2)

{
                    /* 0x847d0  1592  segm_adjust_ea */
  if (param_2 != 0) {
    if (param_1 == 0) {
      return *(ulonglong *)
              (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x18) + 0x10) & param_2;
    }
    if ((*(char *)(param_1 + 0x2b) == '\0') || (*(char *)(param_1 + 0x2b) == '\x01')) {
      return param_2 & 0xffffffff;
    }
  }
  return param_2;
}

