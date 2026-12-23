// requested: get_custom_data_type
// resolved: get_custom_data_type @ 1000a9840


undefined8 get_custom_data_type(uint param_1)

{
  longlong *plVar1;
  
                    /* 0xa9840  555  get_custom_data_type */
  if (((int)param_1 < 1) ||
     (plVar1 = *(longlong **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5f0),
     (ulonglong)plVar1[1] <= (ulonglong)param_1)) {
    return 0;
  }
  return *(undefined8 *)(*plVar1 + (longlong)(int)param_1 * 0x30);
}

