// requested: process_zipfile
// resolved: process_zipfile @ 1003cb3f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void process_zipfile(undefined8 param_1,code *param_2,undefined8 param_3)

{
  longlong lVar1;
  int iVar2;
  int iVar3;
  undefined8 uVar4;
  ulonglong uVar5;
  int iVar6;
  undefined1 auStack_1f8 [32];
  undefined8 uStack_1d8;
  undefined4 uStack_1d0;
  undefined1 *puStack_1c8;
  undefined4 uStack_1c0;
  longlong lStack_1b8;
  longlong *plStack_1b0;
  ulonglong auStack_1a8 [2];
  undefined1 auStack_198 [12];
  undefined4 uStack_18c;
  undefined8 uStack_180;
  undefined8 uStack_178;
  undefined4 uStack_15c;
  undefined1 auStack_138 [256];
  ulonglong uStack_38;
  
                    /* 0x3cb3f0  1324  process_zipfile */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_1f8;
  lStack_1b8 = func_0x000101619290();
  if (lStack_1b8 != 0) {
    plStack_1b0 = &lStack_1b8;
    iVar2 = func_0x000101618e00(lStack_1b8,auStack_1a8);
    if (auStack_1a8[0] != 0) {
      iVar6 = 1;
      while (lVar1 = lStack_1b8, iVar2 == 0) {
        uStack_1c0 = 0;
        puStack_1c8 = (undefined1 *)0x0;
        uStack_1d0 = 0;
        uStack_1d8 = 0;
        iVar2 = FUN_101618d90(lStack_1b8,auStack_198,auStack_138,0x100);
        if ((iVar2 == 0) && (iVar2 = FUN_101619300(lVar1), iVar2 == 0)) {
          uVar4 = func_0x000101618de0(lVar1);
          FUN_101618ce0(lVar1);
          puStack_1c8 = auStack_138;
          uStack_1d0 = uStack_15c;
          uStack_1d8 = uStack_178;
          iVar2 = (*param_2)(param_3,uVar4,uStack_18c,uStack_180);
        }
        iVar3 = 0;
        if (iVar2 < 0) {
          iVar3 = -iVar2;
        }
        if ((iVar3 != 0) ||
           ((uVar5 = (ulonglong)iVar6, uVar5 < auStack_1a8[0] &&
            (iVar2 = FUN_101618ea0(lStack_1b8), iVar2 != 0)))) break;
        iVar2 = 0;
        iVar6 = iVar6 + 1;
        if (auStack_1a8[0] <= uVar5) break;
      }
    }
    FUN_101618c90(lStack_1b8);
  }
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_1f8);
  return;
}

