// requested: get_custom_refinfo
// resolved: get_custom_refinfo @ 10009dc40


undefined8 get_custom_refinfo(uint param_1)

{
  longlong lVar1;
  
                    /* 0x9dc40  558  get_custom_refinfo */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
  param_1 = param_1 & 0xffffffbf;
  if (((int)param_1 < 0) || (*(ulonglong *)(lVar1 + 0x68) <= (ulonglong)param_1)) {
    return 0;
  }
  return *(undefined8 *)(*(longlong *)(lVar1 + 0x60) + (longlong)(int)param_1 * 0x10);
}

