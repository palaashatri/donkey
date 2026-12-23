// requested: 0x130002ea0
// resolved: FUN_130002ea0 @ 130002ea0


undefined8 FUN_130002ea0(longlong param_1)

{
  short sVar1;
  uint uVar2;
  ulonglong uVar3;
  
  sVar1 = get_word(*(undefined8 *)(param_1 + 0x10));
  if (sVar1 != -1) {
    if (*(short *)(param_1 + 0x18) != 0x3b) {
      return 1;
    }
    uVar3 = 0;
    do {
      sVar1 = get_word(*(longlong *)(param_1 + 0x10) - uVar3);
      if (sVar1 != 0) {
        return 1;
      }
      uVar2 = (int)uVar3 + 2;
      uVar3 = (ulonglong)uVar2;
    } while ((int)uVar2 < 0x10);
  }
  return 0;
}

