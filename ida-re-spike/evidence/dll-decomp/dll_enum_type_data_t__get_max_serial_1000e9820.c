// requested: enum_type_data_t__get_max_serial
// resolved: enum_type_data_t__get_max_serial @ 1000e9820


ulonglong enum_type_data_t__get_max_serial(longlong param_1,undefined8 param_2)

{
  ulonglong uVar1;
  byte abStackX_8 [32];
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  byte *pbStack_30;
  undefined **ppuStack_10;
  
                    /* 0xe9820  403  enum_type_data_t__get_max_serial */
  abStackX_8[0] = 0;
  if ((*(byte *)(param_1 + 0x34) & 0x10) == 0) {
    uVar1 = FUN_1000e86a0(param_1,param_2,0,0xffffffffffffffff);
    return uVar1;
  }
  puStack_48 = &UNK_1019972b0;
  pbStack_30 = abStackX_8;
  ppuStack_10 = &puStack_48;
  lStack_40 = param_1;
  uStack_38 = param_2;
  FUN_10004a8d0(param_1,&puStack_48,0);
  return (ulonglong)abStackX_8[0];
}

