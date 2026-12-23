// requested: 0x140001090
// resolved: FUN_140001090 @ 140001090


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001090(undefined8 param_1)

{
  code *pcVar1;
  char cVar2;
  undefined2 uVar3;
  ushort uVar4;
  uint uVar5;
  undefined8 uVar6;
  longlong lVar7;
  uint uVar8;
  uint uVar9;
  ulonglong uVar10;
  undefined4 uVar11;
  undefined1 auStack_1b8 [32];
  undefined4 uStack_198;
  undefined1 auStack_188 [16];
  undefined8 uStack_178;
  undefined8 uStack_170;
  undefined1 auStack_168 [16];
  undefined8 uStack_158;
  undefined1 auStack_150 [4];
  undefined4 uStack_14c;
  char cStack_147;
  undefined8 uStack_140;
  undefined8 uStack_138;
  undefined1 auStack_130 [16];
  undefined8 uStack_120;
  longlong lStack_118;
  undefined8 uStack_110;
  undefined4 uStack_108;
  undefined8 uStack_f8;
  undefined8 uStack_f0;
  undefined8 uStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  undefined2 uStack_d0;
  undefined4 uStack_ce;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  undefined1 uStack_40;
  undefined4 uStack_3c;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_140008040 ^ (ulonglong)auStack_1b8;
  func_0x000140004382(&UNK_14000667c,1);
  FUN_140001ec0(auStack_150,param_1);
  uStack_158 = 0xffffffffffffffff;
  uVar8 = -(uint)(cStack_147 != '\0') & 0x200;
  func_0x000140004346(&uStack_158,&UNK_140006688,0,1);
  uStack_198 = 0x48;
  func_0x00014000434c(uStack_158,&UNK_14000669c,&UNK_140006694,0);
  FUN_140003630(auStack_150,&uStack_158);
  uVar11 = (undefined4)((unkuint9)_auStack_150 >> 0x20);
  uVar5 = (uint)_auStack_150;
  uStack_178 = uStack_140;
  uStack_170 = uStack_138;
  auStack_168 = auStack_130;
  if (auStack_130[7] != '\0') {
    uStack_198 = 0;
    uVar9 = 0x400000;
    if (uVar5 < 0x400000) {
      uVar9 = uVar5;
    }
    uVar6 = FUN_1400025e0(param_1,uVar8,uVar9,0x80);
    FUN_140002770((int)((unkuint9)_auStack_150 >> 0x20));
    FUN_140002500(0x6000,0x8000,&UNK_1400065d4);
    goto code_r0x00014000145a;
  }
  if (auStack_130[6] != '\0') {
    uStack_198 = 0;
    uVar9 = 0x100000;
    if (uVar5 < 0x100000) {
      uVar9 = uVar5;
    }
    uVar6 = FUN_140002250(param_1,uVar8,uVar9,0xc0);
    FUN_1400023d0((int)((unkuint9)_auStack_150 >> 0x20),0);
    FUN_140002500(0x4800,0x4840,&UNK_1400065d8);
    FUN_140002500(0x500000,0x600000,&UNK_1400065e0);
    goto code_r0x00014000145a;
  }
  if (auStack_130[5] != '\0') {
    uStack_198 = 0;
    uVar9 = 0x200000;
    if (uVar5 < 0x200000) {
      uVar9 = uVar5;
    }
    uVar6 = FUN_1400025e0(param_1,uVar8,uVar9,0x80);
    uStack_198 = 0;
    uVar9 = 0x400000;
    if (uVar5 < 0x400000) {
      uVar9 = uVar5;
    }
    FUN_140002250(param_1,uVar8,uVar9,0xc0);
    FUN_140002770((int)((unkuint9)_auStack_150 >> 0x20));
    FUN_140002500(0x4800,0x4808,&UNK_1400065ec);
    goto code_r0x00014000145a;
  }
  switch((int)uStack_138) {
  case 0:
    uStack_198 = 0;
    uVar9 = 0x400000;
    if (uVar5 < 0x400000) {
      uVar9 = uVar5;
    }
    uVar6 = FUN_1400025e0(param_1,uVar8,uVar9,0x80);
    goto code_r0x000140001317;
  case 1:
    uStack_198 = 0;
    uVar9 = 0x400000;
    if (uVar5 < 0x400000) {
      uVar9 = uVar5;
    }
    uVar6 = FUN_140002250(param_1,uVar8,uVar9,0xc0);
    FUN_1400023d0((int)((unkuint9)_auStack_150 >> 0x20),0x20);
    break;
  case 2:
    uStack_198 = 0;
    uVar9 = 0x200000;
    if (uVar5 < 0x200000) {
      uVar9 = uVar5;
    }
    uVar6 = FUN_1400025e0(param_1,uVar8,uVar9,0x80);
    uStack_198 = 0;
    uVar9 = 0x400000;
    if (uVar5 < 0x400000) {
      uVar9 = uVar5;
    }
    FUN_140002250(param_1,uVar8,uVar9,0x40);
code_r0x000140001317:
    FUN_140002770(uStack_14c);
    break;
  case 3:
    if (uVar5 < 0x400001) {
      uVar6 = 0xffffffffffffffff;
    }
    else {
      uStack_198 = 0x400000;
      uVar6 = FUN_140002250(param_1,uVar8,uVar5 - 0x400000,0x40);
      uStack_198 = 0;
      uVar9 = 0x400000;
      if (uVar5 < 0x400000) {
        uVar9 = uVar5;
      }
      FUN_140002250(param_1,uVar8,uVar9,0xc0);
      uVar11 = (undefined4)((unkuint9)_auStack_150 >> 0x20);
    }
    FUN_1400023d0(uVar11,0x20);
    break;
  case 4:
    uVar6 = FUN_140002b00(param_1,uVar8,uVar5,uVar11);
    break;
  case 5:
    uVar6 = FUN_1400028c0(param_1,uVar8,uVar5,uVar11);
    break;
  default:
    uVar6 = func_0x000140002d40(auStack_150);
    FUN_140002220(&UNK_1400066a8,uVar6);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
code_r0x00014000145a:
  func_0x000140004340(0xe,uVar6);
  FUN_140002500(0x2100,0x2140,&UNK_140006574);
  FUN_140002500(0x2140,0x2144,&UNK_140006578);
  FUN_140002500(0x2180,0x2184,&UNK_14000657c);
  FUN_140002500(0x4016,0x4018,&UNK_140006584);
  FUN_140002500(0x4200,0x4220,&UNK_14000658c);
  FUN_140002500(0x4300,0x4380,&UNK_140006594);
  uStack_c0 = _UNK_140006870;
  uStack_b8 = _UNK_140006878;
  uStack_e8 = 0;
  uStack_b0 = _UNK_140006870;
  uStack_a8 = _UNK_140006878;
  uStack_e0 = 0;
  uStack_a0 = _UNK_140006870;
  uStack_98 = _UNK_140006878;
  uStack_d8 = 0;
  uStack_90 = _UNK_140006870;
  uStack_88 = _UNK_140006878;
  uStack_d0 = 0;
  uStack_80 = _UNK_140006870;
  uStack_78 = _UNK_140006878;
  uStack_ce = 0;
  uStack_70 = _UNK_140006870;
  uStack_68 = _UNK_140006878;
  uStack_3c = 0xffffffff;
  uStack_60 = _UNK_140006870;
  uStack_58 = _UNK_140006878;
  uStack_f8 = 0x7e0000;
  uStack_50 = _UNK_140006870;
  uStack_48 = _UNK_140006878;
  uStack_f0 = 0x800000;
  uStack_40 = 0xc;
  uStack_c8 = func_0x000140004352(0x7e000);
  func_0x000140004334(&uStack_120,0x10,&UNK_140006598);
  cVar2 = func_0x000140004358(&uStack_f8,&uStack_120,0,0x21);
  if (cVar2 == '\0') {
    FUN_140002220(&UNK_140006558,&uStack_120);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  if (auStack_130[3] != '\0') {
    FUN_140002500(0x2800,0x2802,&UNK_140006650);
  }
  if (auStack_130[4] != '\0') {
    FUN_140002500(0x4840,0x4843,&UNK_140006660);
  }
  uVar6 = FUN_140003b60(auStack_188,0xfffc);
  uVar3 = func_0x00014000436a(uVar6);
  uVar3 = FUN_140003b60(auStack_188,uVar3);
  func_0x000140004340(0xf,uVar3);
  FUN_140002090(auStack_188,0xfffc,&UNK_1400066c0,1);
  FUN_140002090(auStack_188,0xffea,&UNK_1400066d8,1);
  FUN_140002090(auStack_188,0xffee,&UNK_1400066e8,1);
  FUN_140002090(auStack_188,0xfffe,&UNK_1400066f8,1);
  uVar6 = FUN_140003b60(auStack_188,0xffe4);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar4 = func_0x00014000436a(uVar6);
  uVar10 = (ulonglong)uVar4;
  lVar7 = FUN_140003b60(auStack_188,uVar10);
  if ((uVar10 != 0) && (uVar10 != 0xffff)) {
    uVar5 = func_0x000140004364(lVar7,4);
    if ((uVar5 & 0xc000) != 0x4000) {
      func_0x000140004394(lVar7,&UNK_140006710,1);
    }
    lStack_118 = lVar7 - uVar10;
    uStack_108 = 1;
    uStack_120 = 0xffffffffffffffff;
    uStack_110 = 0;
    func_0x00014000439a(uVar6,0xf,&uStack_120);
    func_0x00014000437c(uVar6,&UNK_140006710,0);
  }
  uVar6 = FUN_140003b60(auStack_188,0xffe6);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar4 = func_0x00014000436a(uVar6);
  uVar10 = (ulonglong)uVar4;
  lVar7 = FUN_140003b60(auStack_188,uVar10);
  if ((uVar10 != 0) && (uVar10 != 0xffff)) {
    uVar5 = func_0x000140004364(lVar7,4);
    if ((uVar5 & 0xc000) != 0x4000) {
      func_0x000140004394(lVar7,&UNK_140006720,1);
    }
    lStack_118 = lVar7 - uVar10;
    uStack_108 = 1;
    uStack_120 = 0xffffffffffffffff;
    uStack_110 = 0;
    func_0x00014000439a(uVar6,0xf,&uStack_120);
    func_0x00014000437c(uVar6,&UNK_140006720,0);
  }
  uVar6 = FUN_140003b60(auStack_188,0xffe8);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar4 = func_0x00014000436a(uVar6);
  uVar10 = (ulonglong)uVar4;
  lVar7 = FUN_140003b60(auStack_188,uVar10);
  if ((uVar10 != 0) && (uVar10 != 0xffff)) {
    uVar5 = func_0x000140004364(lVar7,4);
    if ((uVar5 & 0xc000) != 0x4000) {
      func_0x000140004394(lVar7,&UNK_140006730,1);
    }
    lStack_118 = lVar7 - uVar10;
    uStack_108 = 1;
    uStack_120 = 0xffffffffffffffff;
    uStack_110 = 0;
    func_0x00014000439a(uVar6,0xf,&uStack_120);
    func_0x00014000437c(uVar6,&UNK_140006730,0);
  }
  uVar6 = FUN_140003b60(auStack_188,0xffec);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar4 = func_0x00014000436a(uVar6);
  uVar10 = (ulonglong)uVar4;
  lVar7 = FUN_140003b60(auStack_188,uVar10);
  if ((uVar10 != 0) && (uVar10 != 0xffff)) {
    uVar5 = func_0x000140004364(lVar7,4);
    if ((uVar5 & 0xc000) != 0x4000) {
      func_0x000140004394(lVar7,&UNK_140006748,1);
    }
    lStack_118 = lVar7 - uVar10;
    uStack_108 = 1;
    uStack_120 = 0xffffffffffffffff;
    uStack_110 = 0;
    func_0x00014000439a(uVar6,0xf,&uStack_120);
    func_0x00014000437c(uVar6,&UNK_140006748,0);
  }
  uVar6 = FUN_140003b60(auStack_188,0xfff4);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar4 = func_0x00014000436a(uVar6);
  uVar10 = (ulonglong)uVar4;
  lVar7 = FUN_140003b60(auStack_188,uVar10);
  if ((uVar10 != 0) && (uVar10 != 0xffff)) {
    uVar5 = func_0x000140004364(lVar7,4);
    if ((uVar5 & 0xc000) != 0x4000) {
      func_0x000140004394(lVar7,&UNK_140006760,1);
    }
    lStack_118 = lVar7 - uVar10;
    uStack_108 = 1;
    uStack_120 = 0xffffffffffffffff;
    uStack_110 = 0;
    func_0x00014000439a(uVar6,0xf,&uStack_120);
    func_0x00014000437c(uVar6,&UNK_140006760,0);
  }
  uVar6 = FUN_140003b60(auStack_188,0xfff8);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar4 = func_0x00014000436a(uVar6);
  uVar10 = (ulonglong)uVar4;
  lVar7 = FUN_140003b60(auStack_188,uVar10);
  if ((uVar10 != 0) && (uVar10 != 0xffff)) {
    uVar5 = func_0x000140004364(lVar7,4);
    if ((uVar5 & 0xc000) != 0x4000) {
      func_0x000140004394(lVar7,&UNK_140006778,1);
    }
    lStack_118 = lVar7 - uVar10;
    uStack_108 = 1;
    uStack_120 = 0xffffffffffffffff;
    uStack_110 = 0;
    func_0x00014000439a(uVar6,0xf,&uStack_120);
    func_0x00014000437c(uVar6,&UNK_140006778,0);
  }
  uVar6 = FUN_140003b60(auStack_188,0xfffa);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar4 = func_0x00014000436a(uVar6);
  uVar10 = (ulonglong)uVar4;
  lVar7 = FUN_140003b60(auStack_188,uVar10);
  if ((uVar10 != 0) && (uVar10 != 0xffff)) {
    uVar5 = func_0x000140004364(lVar7,4);
    if ((uVar5 & 0xc000) != 0x4000) {
      func_0x000140004394(lVar7,&UNK_140006790,1);
    }
    lStack_118 = lVar7 - uVar10;
    uStack_108 = 1;
    uStack_120 = 0xffffffffffffffff;
    uStack_110 = 0;
    func_0x00014000439a(uVar6,0xf,&uStack_120);
    func_0x00014000437c(uVar6,&UNK_140006790,0);
  }
  uVar6 = FUN_140003b60(auStack_188,0xffe0);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar6 = FUN_140003b60(auStack_188,0xffe2);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar6 = FUN_140003b60(auStack_188,0xfff0);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar6 = FUN_140003b60(auStack_188,0xfff2);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  uVar6 = FUN_140003b60(auStack_188,0xfff6);
  func_0x000140004370(uVar6,0x10000000,2,0xffffffffffffffff);
  lVar7 = FUN_140003b60(auStack_188,0xffc0);
  func_0x000140004394(lVar7,&UNK_1400067a8,0);
  func_0x000140004376(lVar7,0x15,0);
  func_0x00014000437c(lVar7,&UNK_1400067b8,0);
  func_0x000140004370(lVar7 + 0x15,0,1,0xffffffffffffffff);
  func_0x00014000437c(lVar7 + 0x15,&UNK_1400067c8,0);
  func_0x000140004370(lVar7 + 0x16,0,1,0xffffffffffffffff);
  func_0x00014000437c(lVar7 + 0x16,&UNK_1400067f0,0);
  func_0x000140004370(lVar7 + 0x17,0,1,0xffffffffffffffff);
  func_0x00014000437c(lVar7 + 0x17,&UNK_1400067f8,0);
  func_0x000140004370(lVar7 + 0x18,0,1,0xffffffffffffffff);
  func_0x00014000437c(lVar7 + 0x18,&UNK_140006808,0);
  func_0x000140004370(lVar7 + 0x19,0,1,0xffffffffffffffff);
  func_0x00014000437c(lVar7 + 0x19,&UNK_140006818,0);
  func_0x000140004370(lVar7 + 0x1a,0,1,0xffffffffffffffff);
  func_0x00014000437c(lVar7 + 0x1a,&UNK_140006820,0);
  func_0x000140004370(lVar7 + 0x1b,0,1,0xffffffffffffffff);
  func_0x00014000437c(lVar7 + 0x1b,&UNK_140006830,0);
  func_0x000140004370(lVar7 + 0x1c,0x10000000,2,0xffffffffffffffff);
  func_0x00014000437c(lVar7 + 0x1c,&UNK_140006840,0);
  func_0x000140004370(lVar7 + 0x1e,0x10000000,2,0xffffffffffffffff);
  func_0x00014000437c(lVar7 + 0x1e,&UNK_140006858,0);
  FUN_140004450(uStack_38 ^ (ulonglong)auStack_1b8);
  return;
}

