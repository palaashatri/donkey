// requested: 0x18000c610
// resolved: FUN_18000c610 @ 18000c610


ulonglong FUN_18000c610(longlong param_1,byte param_2)

{
  ulonglong uVar1;
  
  if (param_2 != 0) {
    uVar1 = FUN_180012b80();
    if ((char)uVar1 == '\0') {
      return uVar1;
    }
    FUN_180012370(*(undefined8 *)(param_1 + 0x28));
    if (*(ulonglong *)(*(longlong *)(param_1 + 0x28) + 0x80) < 2) {
      *(undefined8 *)(param_1 + 0x48) = 0;
      return (ulonglong)param_2;
    }
    FUN_180004c60();
  }
  return (ulonglong)param_2;
}

