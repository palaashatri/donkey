// requested: set_merge_state
// resolved: set_merge_state @ 100131de0


void set_merge_state(uint param_1)

{
                    /* 0x131de0  1655  set_merge_state */
  if (param_1 != uRam0000000101fddcc0) {
    if ((param_1 & 0xfffffffb) == 0) {
      FUN_10012b3a0(0x101fddcd0);
    }
    uRam0000000101fddcc0 = param_1;
  }
  return;
}

