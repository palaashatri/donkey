// requested: hexplace_t__equals
// resolved: hexplace_t__equals @ 10004a670


undefined8 hexplace_t__equals(longlong param_1,longlong param_2)

{
  undefined8 uVar1;
  
                    /* 0x4a670  878  hexplace_t__equals */
  if (*(ulonglong *)(param_1 + 0x10) == *(ulonglong *)(param_2 + 0x10)) {
    return 1;
  }
  uVar1 = 0xffffffff;
  if (*(ulonglong *)(param_2 + 0x10) < *(ulonglong *)(param_1 + 0x10)) {
    uVar1 = 1;
  }
  return CONCAT71((int7)((ulonglong)uVar1 >> 8),(int)uVar1 == 0);
}

