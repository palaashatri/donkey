// requested: 0x1800533f0
// resolved: FUN_1800533f0 @ 1800533f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1800533f0(undefined8 *param_1)

{
  undefined8 uVar1;
  longlong lVar2;
  ulonglong uVar3;
  code *pcVar4;
  longlong *plVar5;
  ulonglong uVar6;
  undefined4 uVar7;
  undefined1 auStack_178 [32];
  longlong *plStack_158;
  undefined8 uStack_150;
  undefined8 *puStack_148;
  undefined1 auStack_138 [24];
  short sStack_120;
  undefined4 uStack_108;
  uint uStack_104;
  uint uStack_a8;
  int iStack_a4;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_18006b0c0 ^ (ulonglong)auStack_178;
  puStack_148 = param_1;
  uVar1 = func_0x0001800550ba();
  param_1[1] = uVar1;
  uVar1 = func_0x0001800550c0();
  param_1[2] = uVar1;
  uVar1 = func_0x0001800550c6();
  param_1[3] = uVar1;
  param_1[4] = 0;
  param_1[5] = 0;
  param_1[6] = 0;
  param_1[7] = 0;
  param_1[8] = 0;
  param_1[9] = 0;
  param_1[10] = 0;
  param_1[0xb] = 0;
  uVar6 = 0;
  param_1[0xc] = 0;
  *param_1 = &UNK_18005fa10;
  FUN_180051930(param_1 + 0xd,param_1);
  func_0x000180054f46(&plStack_158,&UNK_18005ec80,0,0);
  lVar2 = func_0x000180055078(plStack_158,auStack_138,0xf8);
  if (((lVar2 == 0xf8) && (uStack_a8 != 0)) && (uStack_a8 < iStack_a4 + uStack_a8)) {
    uVar3 = func_0x000180055072(0x5d);
    if ((uVar3 == 0) &&
       (uVar3 = func_0x000180054f64(plStack_158,0xfffffffffffffffe,0x41), uVar3 == 0)) {
      uVar3 = CONCAT44(uStack_104,uStack_108);
      if (sStack_120 != 0x20b) {
        uVar3 = (ulonglong)uStack_104;
      }
      if (uVar3 == 0) goto code_r0x0001800535f3;
    }
    if (uVar3 != 0xffffffffffffffff) {
      FUN_180050680(param_1 + 0x66,param_1[99] + 0x40);
      FUN_180050680(param_1 + 0xf4,param_1[0xf1] + 0x40);
      plVar5 = param_1 + 0xd;
      FUN_18000a080(plVar5,param_1[0x17]);
      uVar3 = func_0x00018000a300();
      if (*(char *)(param_1 + 0x11) == '\0') {
        plStack_158 = (longlong *)0x0;
        uStack_150 = 0;
        param_1[0xf] = 0;
        param_1[0x10] = 0;
        pcVar4 = (code *)func_0x000180054eec();
        (*pcVar4)(0xcb,param_1 + 0xf,&plStack_158);
        *(undefined1 *)(param_1 + 0x11) = 1;
        plVar5 = plStack_158;
        func_0x000180054ee6();
      }
      if (uVar3 != 0) {
        do {
          if (*(char *)(param_1 + 0x11) == '\0') {
            uVar7 = FUN_1800093c0();
            FUN_1800518a0(uVar7,plVar5,*(undefined8 *)(*plVar5 + 8));
            func_0x0001800550e4(*plVar5,0x40);
            return;
          }
          uVar7 = *(undefined4 *)(&DAT_18006b000 + uVar6 * 4);
          pcVar4 = (code *)func_0x000180054eec();
          plVar5 = (longlong *)0xcd;
          (*pcVar4)(0xcd,param_1 + 0xf,uVar7);
          uVar6 = uVar6 + 1;
        } while (uVar6 < uVar3);
      }
      FUN_18000a1b0(param_1 + 0xd);
      FUN_18000a530(param_1 + 0xd);
      goto code_r0x0001800535fb;
    }
  }
code_r0x0001800535f3:
  *(undefined1 *)(param_1 + 0x50) = 0;
code_r0x0001800535fb:
  FUN_180055620(uStack_38 ^ (ulonglong)auStack_178);
  return;
}

