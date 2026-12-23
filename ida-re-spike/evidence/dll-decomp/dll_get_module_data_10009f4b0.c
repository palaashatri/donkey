// requested: get_module_data
// resolved: get_module_data @ 10009f4b0


undefined8 get_module_data(int param_1)

{
                    /* 0x9f4b0  694  get_module_data */
  if (((cRam0000000101fddb48 == '\0') || (param_1 == 0)) ||
     (*(ulonglong *)(lRam0000000101fddb40 + 0xa8) <= (ulonglong)(longlong)param_1)) {
    return 0;
  }
  return *(undefined8 *)(*(longlong *)(lRam0000000101fddb40 + 0xa0) + (longlong)param_1 * 8);
}

