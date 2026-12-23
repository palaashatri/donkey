// requested: set_outfile_encoding_idx
// resolved: set_outfile_encoding_idx @ 1001d5980


undefined8 set_outfile_encoding_idx(int param_1)

{
  int aiStackX_8 [8];
  
                    /* 0x1d5980  1665  set_outfile_encoding_idx */
  if ((param_1 < 0) ||
     (*(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x618) + 0x10) <=
      (ulonglong)(longlong)param_1)) {
    return 0;
  }
  aiStackX_8[0] = param_1;
  FUN_1000eae10(*(longlong *)(lRam0000000101fddb40 + 0x618) + 0x2c,aiStackX_8,0xb4);
  return 1;
}

