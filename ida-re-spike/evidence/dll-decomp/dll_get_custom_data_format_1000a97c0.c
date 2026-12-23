// requested: get_custom_data_format
// resolved: get_custom_data_format @ 1000a97c0


undefined8 get_custom_data_format(uint param_1)

{
                    /* 0xa97c0  553  get_custom_data_format */
  if (((int)param_1 < 1) ||
     (*(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x5f0) + 0x58) <= (ulonglong)param_1)) {
    return 0;
  }
  return *(undefined8 *)
          (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x5f0) + 0x50) +
          (longlong)(int)param_1 * 0x10);
}

