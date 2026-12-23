// requested: hexplace_t__compare2
// resolved: hexplace_t__compare @ 10004a190


undefined8 hexplace_t__compare(longlong param_1,longlong param_2)

{
  undefined8 uVar1;
  
                    /* 0x4a190  871  hexplace_t__compare
                       0x4a190  872  hexplace_t__compare2 */
  if (*(ulonglong *)(param_1 + 0x10) == *(ulonglong *)(param_2 + 0x10)) {
    return 0;
  }
  uVar1 = 0xffffffff;
  if (*(ulonglong *)(param_2 + 0x10) < *(ulonglong *)(param_1 + 0x10)) {
    uVar1 = 1;
  }
  return uVar1;
}

