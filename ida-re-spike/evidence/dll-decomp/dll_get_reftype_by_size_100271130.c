// requested: get_reftype_by_size
// resolved: get_reftype_by_size @ 100271130


undefined1 get_reftype_by_size(longlong param_1)

{
                    /* 0x271130  762  get_reftype_by_size */
  if (param_1 == 1) {
    return 10;
  }
  if (param_1 == 2) {
    return 1;
  }
  if (param_1 == 4) {
    return 2;
  }
  if ((param_1 == 8) || (param_1 == 0x10)) {
    return 9;
  }
  return 0xff;
}

