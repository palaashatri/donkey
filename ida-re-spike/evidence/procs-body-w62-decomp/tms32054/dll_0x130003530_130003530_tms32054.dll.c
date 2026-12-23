// requested: 0x130003530
// resolved: FUN_130003530 @ 130003530


void FUN_130003530(longlong param_1,longlong param_2,ulonglong param_3,char param_4)

{
  longlong lVar1;
  
  if (param_4 != '\0') {
    lVar1 = get_sreg(*(undefined8 *)(param_2 + 0x10),0x2f);
    if (lVar1 == -1) {
      return;
    }
    param_3 = (ulonglong)((uint)lVar1 & 0x1ff) << 7 | (ulonglong)((uint)param_3 & 0x7f);
  }
  use_mapping(*(longlong *)(param_1 + 0xe0) + param_3);
  return;
}

