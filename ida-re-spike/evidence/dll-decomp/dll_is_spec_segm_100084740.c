// requested: is_spec_segm
// resolved: is_spec_segm @ 100084740


undefined1 is_spec_segm(char param_1)

{
                    /* 0x84740  1027  is_spec_segm */
  if ((((param_1 == '\x01') || (param_1 == '\x06')) || (param_1 == '\n')) || (param_1 == '\v')) {
    return 1;
  }
  return 0;
}

