// requested: idaplace_t__equals
// resolved: idaplace_t__equals @ 1000a5760


undefined8 idaplace_t__equals(longlong param_1,longlong param_2)

{
  undefined8 uVar1;
  
                    /* 0xa5760  910  idaplace_t__equals */
  if (*(ulonglong *)(param_1 + 0x10) == *(ulonglong *)(param_2 + 0x10)) {
    return 1;
  }
  uVar1 = 0xffffffff;
  if (*(ulonglong *)(param_2 + 0x10) < *(ulonglong *)(param_1 + 0x10)) {
    uVar1 = 1;
  }
  return CONCAT71((int7)((ulonglong)uVar1 >> 8),(int)uVar1 == 0);
}

