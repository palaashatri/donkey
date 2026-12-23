// requested: idaplace_t__compare2
// resolved: idaplace_t__compare @ 1000a5530


undefined8 idaplace_t__compare(longlong param_1,longlong param_2)

{
  undefined8 uVar1;
  
                    /* 0xa5530  904  idaplace_t__compare
                       0xa5530  905  idaplace_t__compare2 */
  if (*(ulonglong *)(param_1 + 0x10) == *(ulonglong *)(param_2 + 0x10)) {
    return 0;
  }
  uVar1 = 0xffffffff;
  if (*(ulonglong *)(param_2 + 0x10) < *(ulonglong *)(param_1 + 0x10)) {
    uVar1 = 1;
  }
  return uVar1;
}

