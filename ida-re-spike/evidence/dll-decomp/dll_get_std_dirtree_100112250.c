// requested: get_std_dirtree
// resolved: get_std_dirtree @ 100112250


undefined8 get_std_dirtree(uint param_1)

{
                    /* 0x112250  795  get_std_dirtree */
  if (param_1 < 7) {
    return *(undefined8 *)
            (*(longlong *)(lRam0000000101fddb40 + 0x610) + 8 + (longlong)(int)param_1 * 8);
  }
  return 0;
}

