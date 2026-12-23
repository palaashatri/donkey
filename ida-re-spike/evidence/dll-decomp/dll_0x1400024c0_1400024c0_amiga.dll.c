// requested: 0x1400024c0
// resolved: FUN_1400024c0 @ 1400024c0


undefined8 FUN_1400024c0(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lVar1;
  uint auStack_18 [4];
  
  func_0x0001400028ba(param_3,0,0);
  lVar1 = func_0x0001400028ae(param_3,auStack_18,4);
  if ((lVar1 == 4) &&
     (((auStack_18[0] & 0xff0000 | auStack_18[0] >> 0x10) >> 8 |
      (auStack_18[0] & 0xff00 | auStack_18[0] << 0x10) << 8) == 0x3f3)) {
    FUN_1400026f0(param_1,&UNK_140004480,0xf);
    FUN_1400026f0(param_2,&UNK_1400042a4,5);
    return 1;
  }
  return 0;
}

