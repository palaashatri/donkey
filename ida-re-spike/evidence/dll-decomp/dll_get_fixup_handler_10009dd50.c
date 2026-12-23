// requested: get_fixup_handler
// resolved: get_fixup_handler @ 10009dd50


undefined8 get_fixup_handler(uint param_1)

{
  longlong lVar1;
  
                    /* 0x9dd50  620  get_fixup_handler */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
  if ((param_1 & 0xffff) >> 0xf == 0) {
    if ((ushort)((short)param_1 - 1U) < 0x10) {
      return *(undefined8 *)(&UNK_1019945e0 + (ulonglong)(param_1 & 0xffff) * 8);
    }
  }
  else {
    param_1 = param_1 & 0x7fff;
    if ((param_1 != 0) && ((ulonglong)param_1 < *(ulonglong *)(lVar1 + 0x18))) {
      return *(undefined8 *)(*(longlong *)(lVar1 + 0x10) + (ulonglong)param_1 * 0x10);
    }
  }
  return 0;
}

