// requested: close_ids_file
// resolved: close_ids_file @ 101938a60


void close_ids_file(longlong param_1)

{
                    /* 0x1938a60  183  close_ids_file */
  uRam0000000101fe6590 = 0;
  if (param_1 != 0) {
    if (*(longlong *)(param_1 + 0x38) != 0) {
      qfclose();
      *(undefined8 *)(param_1 + 0x38) = 0;
    }
    if (*(longlong *)(param_1 + 0x40) != 0) {
      func_0x0001003afc60();
      *(undefined8 *)(param_1 + 0x40) = 0;
    }
  }
  return;
}

