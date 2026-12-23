// requested: generate_disassembly
// resolved: generate_disassembly @ 100051db0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void generate_disassembly
               (undefined8 param_1,undefined8 param_2,undefined8 param_3,int param_4,
               undefined4 param_5)

{
  longlong lVar1;
  undefined1 auStack_358 [32];
  undefined8 uStack_338;
  undefined8 uStack_330;
  undefined4 uStack_328;
  undefined8 uStack_320;
  undefined *apuStack_318 [12];
  undefined8 uStack_2b8;
  int iStack_2b0;
  longlong lStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  ulonglong uStack_38;
  
                    /* 0x51db0  523  generate_disassembly */
  lVar1 = lRam0000000101fddb40;
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_358;
  uStack_330 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_3,0);
  uStack_320 = 0;
  uStack_328 = 0;
  uStack_338 = param_3;
  FUN_1000b5920(apuStack_318,*(undefined8 *)(lVar1 + 600),lVar1 + 0x380,lVar1 + 0x410);
  if (iRam0000000101f6cc10 < param_4) {
    param_4 = iRam0000000101f6cc10;
  }
  uStack_2b8 = param_1;
  iStack_2b0 = param_4;
  FUN_10004f590(apuStack_318,param_2,param_5);
  apuStack_318[0] = &UNK_10198fa90;
  if (lStack_d0 != 0) {
    uStack_c8 = 0;
    func_0x0001003afc60();
    lStack_d0 = 0;
    uStack_c0 = 0;
  }
  FUN_1000b5a40(apuStack_318);
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_358);
  return;
}

