// requested: print_insn_mnem
// resolved: print_insn_mnem @ 1000beb00


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void print_insn_mnem(longlong *param_1,undefined8 param_2)

{
  char cVar1;
  ulonglong uVar2;
  longlong lVar3;
  char *pcVar4;
  longlong *plVar5;
  bool bVar6;
  char *pcVar7;
  longlong lVar8;
  char *pcVar9;
  int iVar10;
  int iVar11;
  undefined8 uVar12;
  longlong lVar13;
  undefined1 auStack_358 [32];
  undefined8 uStack_338;
  undefined8 uStack_330;
  undefined4 uStack_328;
  undefined8 uStack_320;
  undefined *apuStack_318 [3];
  longlong lStack_300;
  ulonglong uStack_2f8;
  longlong lStack_2f0;
  undefined8 uStack_2d8;
  undefined8 uStack_2c8;
  undefined8 uStack_2c0;
  undefined8 uStack_2b8;
  longlong lStack_2a8;
  undefined8 uStack_2a0;
  undefined8 uStack_298;
  longlong lStack_278;
  undefined8 uStack_270;
  undefined8 uStack_268;
  undefined8 uStack_260;
  undefined1 auStack_238 [360];
  longlong lStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  ulonglong uStack_38;
  
                    /* 0xbeb00  1314  print_insn_mnem */
  plVar5 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_358;
  uVar12 = FUN_10006d8f0(plVar5,param_2,0);
  if (((uint)uVar12 & 0x600) == 0x600) {
    uStack_320 = 0;
    uStack_328 = 0;
    uStack_338 = param_2;
    uStack_330 = uVar12;
    FUN_1000b5920(apuStack_318,*(undefined8 *)(*plVar5 + 600),plVar5[2],plVar5[4]);
    iVar10 = FUN_1000b6d90(plVar5,auStack_238,param_2);
    if (iVar10 < 0) {
      iVar11 = func_0x0001000eec40(plVar5);
      if (iVar11 != 0x19) {
        FUN_10011d090(plVar5,-(char)iVar10,param_2,0);
      }
    }
    else if (iVar10 != 0) {
      lVar13 = FUN_10004bce0(0x12,apuStack_318);
      if (lVar13 == 0) {
        (**(code **)(apuStack_318[0] + 0x110))(apuStack_318,8,0);
      }
      lVar8 = lStack_300;
      lVar13 = *param_1;
      uVar2 = param_1[1];
      lVar3 = param_1[2];
      *param_1 = lStack_300;
      param_1[1] = uStack_2f8;
      param_1[2] = lStack_2f0;
      bVar6 = 1 < uStack_2f8;
      lStack_300 = lVar13;
      uStack_2f8 = uVar2;
      lStack_2f0 = lVar3;
      if (bVar6) {
        tag_remove(param_1,lVar8,0);
      }
      if (1 < (ulonglong)param_1[1]) {
        pcVar4 = (char *)*param_1;
        pcVar9 = pcVar4 + (param_1[1] - 1);
        while (pcVar7 = pcVar9, pcVar4 < pcVar7) {
          cVar1 = pcVar7[-1];
          if ((cVar1 < '\0') || (iVar10 = isspace(cVar1), pcVar9 = pcVar7 + -1, iVar10 == 0)) break;
        }
        FUN_10002c780(param_1,(longlong)pcVar7 - (longlong)pcVar4);
      }
      apuStack_318[0] = &UNK_10198fa90;
      if (lStack_d0 != 0) {
        uStack_c8 = 0;
        func_0x0001003afc60();
        lStack_d0 = 0;
        uStack_c0 = 0;
      }
      apuStack_318[0] = &UNK_101995d48;
      uStack_2b8 = 0;
      uStack_260 = 0;
      uStack_2c8 = 0;
      uStack_2c0 = 0;
      uStack_2d8 = 0;
      if (lStack_278 != 0) {
        uStack_270 = 0;
        func_0x0001003afc60();
        lStack_278 = 0;
        uStack_268 = 0;
      }
      if (lStack_2a8 != 0) {
        uStack_2a0 = 0;
        func_0x0001003afc60();
        lStack_2a8 = 0;
        uStack_298 = 0;
      }
      if (lStack_300 != 0) {
        uStack_2f8 = 0;
        func_0x0001003afc60();
      }
      goto code_r0x0001000bcda1;
    }
    apuStack_318[0] = &UNK_10198fa90;
    if (lStack_d0 != 0) {
      uStack_c8 = 0;
      func_0x0001003afc60();
      lStack_d0 = 0;
      uStack_c0 = 0;
    }
    apuStack_318[0] = &UNK_101995d48;
    uStack_2b8 = 0;
    uStack_260 = 0;
    uStack_2c8 = 0;
    uStack_2c0 = 0;
    uStack_2d8 = 0;
    if (lStack_278 != 0) {
      uStack_270 = 0;
      func_0x0001003afc60();
      lStack_278 = 0;
      uStack_268 = 0;
    }
    if (lStack_2a8 != 0) {
      uStack_2a0 = 0;
      func_0x0001003afc60();
      lStack_2a8 = 0;
      uStack_298 = 0;
    }
    if (lStack_300 != 0) {
      uStack_2f8 = 0;
      func_0x0001003afc60();
    }
  }
code_r0x0001000bcda1:
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_358);
  return;
}

