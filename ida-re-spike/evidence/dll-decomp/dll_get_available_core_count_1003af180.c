// requested: get_available_core_count
// resolved: get_available_core_count @ 1003af180


ulonglong get_available_core_count(void)

{
  uint uVar1;
  int iVar2;
  undefined8 uVar3;
  ulonglong uVar4;
  uint uVar5;
  ulonglong uStackX_8;
  undefined1 auStackX_10 [24];
  
                    /* 0x3af180  535  get_available_core_count */
  uVar5 = 0xffffffff;
  uVar3 = GetCurrentProcess();
  iVar2 = GetProcessAffinityMask(uVar3,&uStackX_8,auStackX_10);
  if (iVar2 != 0) {
    if (uStackX_8 == 0) {
      uVar4 = FUN_1003aec30(1);
      return uVar4;
    }
    uVar5 = 0;
    do {
      uVar1 = uVar5 + 1;
      if ((uStackX_8 & 1) == 0) {
        uVar1 = uVar5;
      }
      uVar5 = uVar1;
      uStackX_8 = uStackX_8 >> 1;
    } while (uStackX_8 != 0);
  }
  return (ulonglong)uVar5;
}

