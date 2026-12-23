// requested: 0x100312520
// resolved: FUN_100312520 @ 100312520


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_100312520(longlong param_1,undefined8 param_2,undefined8 *param_3,undefined4 *param_4,
                  undefined8 param_5,undefined4 param_6,undefined1 *param_7,undefined8 param_8,
                  undefined8 param_9)

{
  undefined8 uVar1;
  code *pcVar2;
  char cVar3;
  longlong lVar4;
  undefined **ppuVar5;
  undefined *puVar6;
  undefined1 auStack_298 [32];
  undefined4 *puStack_278;
  undefined8 uStack_270;
  undefined1 *puStack_268;
  undefined8 uStack_260;
  undefined8 uStack_258;
  undefined2 uStack_250;
  undefined4 auStack_248 [4];
  undefined1 auStack_238 [56];
  undefined8 uStack_200;
  undefined *puStack_1f8;
  undefined *apuStack_1f0 [3];
  longlong alStack_1d8 [7];
  longlong *plStack_1a0;
  undefined **ppuStack_198;
  longlong alStack_188 [3];
  longlong lStack_170;
  undefined8 uStack_168;
  undefined8 uStack_160;
  undefined8 uStack_150;
  undefined1 auStack_c0 [14];
  longlong lStack_b2;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_298;
  puVar6 = &UNK_1019bc8c8;
  if (*(char *)(param_1 + 0x44) == ' ') {
    puVar6 = &UNK_1019bc900;
  }
  uStack_250 = 0x38e;
  uStack_258 = param_9;
  uStack_260 = param_8;
  puStack_268 = param_7;
  uStack_270 = param_5;
  puStack_278 = param_4;
  FUN_10030ea50(alStack_188,puVar6,*(undefined4 *)(param_1 + 0x40),param_6);
  cVar3 = FUN_1003d1760(param_1,param_2,0);
  if ((cVar3 == '\0') || (cVar3 = FUN_1003136a0(alStack_188,param_2,param_1,param_3), cVar3 == '\0')
     ) {
    if (lStack_170 != 0) {
      uStack_168 = 0;
      func_0x0001003afc60();
      lStack_170 = 0;
      uStack_160 = 0;
    }
  }
  else {
    lVar4 = qftell(param_2);
    if (lStack_b2 != lVar4) {
      if (under_debugger == '\0') {
        interr(0xd05);
        pcVar2 = (code *)swi(3);
        (*pcVar2)();
        return;
      }
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
    uVar1 = *param_3;
    auStack_248[0] = 0;
    uStack_200 = 0;
    puStack_268 = auStack_238;
    uStack_270 = CONCAT44(uStack_270._4_4_,*(undefined4 *)(param_1 + 0x48));
    puStack_278 = (undefined4 *)CONCAT44(puStack_278._4_4_,param_6);
    FUN_10030ec60(&puStack_1f8,param_1,param_2,0);
    puStack_278 = auStack_248;
    cVar3 = FUN_10030e980(uVar1,&puStack_1f8,uStack_150,param_1);
    if (cVar3 == '\0') {
      if (ppuStack_198 != (undefined **)0x0) {
        (**(code **)*ppuStack_198)(ppuStack_198,1);
      }
      if (plStack_1a0 != (longlong *)0x0) {
        (**(code **)(*plStack_1a0 + 0x20))(plStack_1a0,plStack_1a0 != alStack_1d8);
        plStack_1a0 = (longlong *)0x0;
      }
      apuStack_1f0[0] = &UNK_1019bc870;
      puStack_1f8 = &UNK_101993c58;
      if (lStack_170 != 0) {
        uStack_168 = 0;
        func_0x0001003afc60();
        lStack_170 = 0;
        uStack_160 = 0;
      }
    }
    else {
      if (ppuStack_198 == (undefined **)0x0) {
        ppuVar5 = apuStack_1f0;
        puVar6 = apuStack_1f0[0];
      }
      else {
        puVar6 = *ppuStack_198;
        ppuVar5 = ppuStack_198;
      }
      cVar3 = (**(code **)(puVar6 + 8))(ppuVar5,auStack_248,4);
      if (cVar3 != '\0') {
        if (ppuStack_198 == (undefined **)0x0) {
          if (*(code **)(apuStack_1f0[0] + 0x18) != is_get_nlist_demangled_name_supported) {
            cVar3 = (**(code **)(apuStack_1f0[0] + 0x18))(apuStack_1f0);
            goto code_r0x000100312714;
          }
        }
        else {
          cVar3 = (**(code **)(*ppuStack_198 + 0x18))();
code_r0x000100312714:
          if (cVar3 == '\0') goto code_r0x0001003127ad;
        }
        FUN_1003103e0(param_1 + 0x30,auStack_c0,0x6d);
        if (ppuStack_198 != (undefined **)0x0) {
          (**(code **)*ppuStack_198)(ppuStack_198,1);
        }
        if (plStack_1a0 != (longlong *)0x0) {
          (**(code **)(*plStack_1a0 + 0x20))(plStack_1a0,plStack_1a0 != alStack_1d8);
          plStack_1a0 = (longlong *)0x0;
        }
        apuStack_1f0[0] = &UNK_1019bc870;
        puStack_1f8 = &UNK_101993c58;
        if (lStack_170 != 0) {
          uStack_168 = 0;
          func_0x0001003afc60();
          lStack_170 = 0;
          uStack_160 = 0;
        }
        if (alStack_188[0] != 0) {
          alStack_188[1] = 0;
          func_0x0001003afc60();
        }
        goto code_r0x000100312840;
      }
code_r0x0001003127ad:
      if (ppuStack_198 != (undefined **)0x0) {
        (**(code **)*ppuStack_198)(ppuStack_198,1);
      }
      if (plStack_1a0 != (longlong *)0x0) {
        (**(code **)(*plStack_1a0 + 0x20))(plStack_1a0,plStack_1a0 != alStack_1d8);
        plStack_1a0 = (longlong *)0x0;
      }
      apuStack_1f0[0] = &UNK_1019bc870;
      puStack_1f8 = &UNK_101993c58;
      if (lStack_170 != 0) {
        uStack_168 = 0;
        func_0x0001003afc60();
        lStack_170 = 0;
        uStack_160 = 0;
      }
    }
  }
  if (alStack_188[0] != 0) {
    alStack_188[1] = 0;
    func_0x0001003afc60();
  }
code_r0x000100312840:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_298);
  return;
}

