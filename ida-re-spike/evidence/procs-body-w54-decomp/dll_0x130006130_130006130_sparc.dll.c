// requested: 0x130006130
// resolved: FUN_130006130 @ 130006130


undefined8 FUN_130006130(longlong param_1,longlong param_2)

{
  byte bVar1;
  short sVar2;
  char cVar3;
  int iVar4;
  int iVar5;
  ulonglong uVar6;
  
  sVar2 = *(short *)(param_2 + 0x18);
  if (sVar2 == 0x34) {
    return 0;
  }
  if ((sVar2 == 0x3a) || (sVar2 == 0x3b)) {
    bVar1 = *(byte *)(param_2 + 0x56);
  }
  else {
    if ((sVar2 != 0x79) && (sVar2 != 0x7a)) goto LAB_130006170;
    bVar1 = *(byte *)(param_2 + 0x2e);
  }
  if ((bVar1 & 1) != 0) {
    return 0;
  }
LAB_130006170:
  if ((*(char *)(param_2 + 0x29) == '\a') &&
     (cVar3 = is_mapped(*(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10) &
                        *(ulonglong *)(param_2 + 0x38)), cVar3 == '\0')) {
    return 0;
  }
  if ((*(short *)(param_2 + 0x18) == 0x34) && (uVar6 = *(ulonglong *)(param_2 + 0x10), 0x83 < uVar6)
     ) {
    iVar5 = 0;
    do {
      uVar6 = uVar6 - 4;
      iVar4 = FUN_1300057b0(uVar6);
      if (iVar4 != 0) {
        return 1;
      }
      iVar5 = iVar5 + 1;
    } while (iVar5 < 0x20);
    if (iVar5 == 0x20) {
      return 0;
    }
  }
  return 1;
}

