// requested: get_custom_data_formats
// resolved: get_custom_data_formats @ 1000a97f0


undefined4 get_custom_data_formats(longlong param_1,int param_2)

{
  longlong lVar1;
  
                    /* 0xa97f0  554  get_custom_data_formats */
  if ((ulonglong)(*(longlong **)(lRam0000000101fddb40 + 0x5f0))[1] <= (ulonglong)(longlong)param_2)
  {
    return 0xffffffff;
  }
  lVar1 = (longlong)param_2 * 0x30 + **(longlong **)(lRam0000000101fddb40 + 0x5f0);
  if (param_1 != 0) {
    FUN_1000a61b0(param_1,lVar1 + 0x18);
  }
  return *(undefined4 *)(lVar1 + 0x20);
}

