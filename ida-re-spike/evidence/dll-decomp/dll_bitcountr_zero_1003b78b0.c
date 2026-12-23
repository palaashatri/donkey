// requested: bitcountr_zero
// resolved: bitcountr_zero @ 1003b78b0


undefined4 bitcountr_zero(ulonglong param_1)

{
                    /* 0x3b78b0  97  bitcountr_zero */
  if (param_1 == 0) {
    return 0x40;
  }
  return *(undefined4 *)(&UNK_1019c7fd0 + ((param_1 - 1 ^ param_1) * 0x3f79d71b4cb0a89 >> 0x3a) * 4)
  ;
}

