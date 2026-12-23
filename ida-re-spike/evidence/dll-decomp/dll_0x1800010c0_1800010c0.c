// requested: 0x1800010c0
// resolved: FUN_1800010c0 @ 1800010c0


undefined8 FUN_1800010c0(void)

{
  longlong lVar1;
  undefined8 uVar2;
  
  lVar1 = FUN_18005a8e0();
  if (lVar1 == 0) {
    FUN_180006ce0(&UNK_180071278);
    return 0;
  }
  lVar1 = func_0x0001800698c8(0xad8);
  uVar2 = 0;
  if (lVar1 != 0) {
    uVar2 = FUN_1800028d0(lVar1);
  }
  return uVar2;
}

