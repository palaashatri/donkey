// requested: segm_adjust_diff
// resolved: segm_adjust_diff @ 100084790


longlong segm_adjust_diff(longlong param_1,longlong param_2)

{
                    /* 0x84790  1591  segm_adjust_diff */
  if (param_2 != 0) {
    if (param_1 == 0) {
      if (*(int *)(*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x18) + 0x18) != 8) {
        param_2 = (longlong)(int)param_2;
      }
    }
    else if ((*(char *)(param_1 + 0x2b) == '\0') || (*(char *)(param_1 + 0x2b) == '\x01')) {
      return (longlong)(int)param_2;
    }
  }
  return param_2;
}

