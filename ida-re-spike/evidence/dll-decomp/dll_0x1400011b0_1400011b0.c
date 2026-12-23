// requested: 0x1400011b0
// resolved: FUN_1400011b0 @ 1400011b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1400011b0(undefined8 param_1)

{
  code *pcVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  undefined1 *puVar8;
  undefined1 uStack0000000000000038;
  undefined1 uStack0000000000000054;
  undefined1 uStack0000000000000058;
  undefined4 uStack_10ac;
  undefined4 uStack_10a8;
  int aiStack_1088 [10];
  int iStack_1060;
  int iStack_105c;
  int iStack_1054;
  undefined1 auStack_1018 [2];
  ushort uStack_1016;
  uint uStack_1014;
  uint auStack_1010 [4];
  uint uStack_1000;
  uint uStack_ffc;
  uint uStack_ff8;
  uint uStack_ff4;
  undefined4 uStack_ff0;
  uint uStack_fec;
  longlong lStack_fe8;
  longlong lStack_fe0;
  char cStack_fc7;
  ulonglong uStack_18;
  undefined8 uStack_10;
  
  uStack_10 = &UNK_1400011d2;
  lVar3 = FUN_140002ae0();
  lVar3 = -lVar3;
  uStack_18 = _DAT_140006040 ^ (longlong)register0x00000020 + lVar3 + -8;
  *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_1400011fa;
  func_0x000140002a00(&UNK_140004448,1);
  *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_140001207;
  func_0x000140002a42(param_1,0,0);
  *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_14000121a;
  func_0x000140002a30(param_1,&uStack0000000000000038 + lVar3,0x80);
  *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_140001224;
  func_0x000140002800(&uStack0000000000000038 + lVar3);
  *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_140001230;
  func_0x0001400029ac(0xc,0);
  *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_140001238;
  lRam00000001400060d8 = func_0x000140002a3c(param_1);
  uVar7 = (ulonglong)*(uint *)(&uStack0000000000000058 + lVar3);
  puVar8 = (undefined1 *)((longlong)register0x00000020 + lVar3 + -8);
  if (uVar7 != 0) {
    if ((ulonglong)(lRam00000001400060d8 - *(int *)(&uStack0000000000000054 + lVar3)) <= uVar7) {
      *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_14000160f;
      FUN_1400025d0(&UNK_140004450);
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_140001268;
    func_0x000140002a42(param_1,(longlong)*(int *)(&uStack0000000000000054 + lVar3),0);
    do {
      *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_140001282;
      func_0x000140002a30(param_1,auStack_1018,8);
      uStack_1016 = uStack_1016 >> 8 | uStack_1016 << 8;
      uStack_1014 = uStack_1014 >> 0x18 | (uStack_1014 & 0xff0000) >> 8 |
                    (uStack_1014 & 0xff00) << 8 | uStack_1014 << 0x18;
      uVar6 = (ulonglong)uStack_1014 + 8;
      if (0xff7 < (ulonglong)uStack_1014) {
        *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_140001629;
        FUN_1400025d0(&UNK_140004470);
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      puVar8 = (undefined1 *)((longlong)register0x00000020 + lVar3 + -8);
      if (uVar7 < uVar6) break;
      uVar7 = uVar7 - uVar6;
      *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_1400012be;
      func_0x000140002a30(param_1,auStack_1010);
      if (uStack_1016 == 4) {
        uStack_1014 = uStack_1014 >> 0x18 | (uStack_1014 & 0xff0000) >> 8 |
                      (uStack_1014 & 0xff00) << 8 | uStack_1014 << 0x18;
        auStack_1010[0] =
             auStack_1010[0] >> 0x18 | (auStack_1010[0] & 0xff0000) >> 8 |
             (auStack_1010[0] & 0xff00) << 8 | auStack_1010[0] << 0x18;
        auStack_1010[1] =
             auStack_1010[1] >> 0x18 | (auStack_1010[1] & 0xff0000) >> 8 |
             (auStack_1010[1] & 0xff00) << 8 | auStack_1010[1] << 0x18;
        auStack_1010[2] =
             auStack_1010[2] >> 0x18 | (auStack_1010[2] & 0xff0000) >> 8 |
             (auStack_1010[2] & 0xff00) << 8 | auStack_1010[2] << 0x18;
        auStack_1010[3] =
             auStack_1010[3] >> 0x18 | (auStack_1010[3] & 0xff0000) >> 8 |
             (auStack_1010[3] & 0xff00) << 8 | auStack_1010[3] << 0x18;
        uStack_1000 = uStack_1000 >> 0x18 | (uStack_1000 & 0xff0000) >> 8 |
                      (uStack_1000 & 0xff00) << 8 | uStack_1000 << 0x18;
        uStack_ffc = uStack_ffc >> 0x18 | (uStack_ffc & 0xff0000) >> 8 | (uStack_ffc & 0xff00) << 8
                     | uStack_ffc << 0x18;
        uStack_ff8 = uStack_ff8 >> 0x18 | (uStack_ff8 & 0xff0000) >> 8 | (uStack_ff8 & 0xff00) << 8
                     | uStack_ff8 << 0x18;
        uStack_ff4 = uStack_ff4 >> 0x18 | (uStack_ff4 & 0xff0000) >> 8 | (uStack_ff4 & 0xff00) << 8
                     | uStack_ff4 << 0x18;
        uStack_ff0 = uStack_ff0 >> 0x18 | (uStack_ff0 & 0xff0000) >> 8 | (uStack_ff0 & 0xff00) << 8
                     | uStack_ff0 << 0x18;
        uStack_fec = uStack_fec >> 0x18 | (uStack_fec & 0xff0000) >> 8 | (uStack_fec & 0xff00) << 8
                     | uStack_fec << 0x18;
        uStack_1016 = 0x400;
        *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_140001331;
        func_0x0001400029ac(0xe,0);
        *(undefined **)((longlong)&uStack_10 + lVar3) = &UNK_14000133f;
        func_0x0001400029ac(0xf,(longlong)(int)uStack_ff4);
        lRam00000001400060d0 = (longlong)(int)uStack_1000;
      }
      puVar8 = (undefined1 *)((longlong)register0x00000020 + lVar3 + -8);
    } while (uVar7 != 0);
  }
  *(undefined **)(puVar8 + -8) = &UNK_14000136a;
  FUN_140001e00(param_1,puVar8 + 0x40,*(undefined4 *)(puVar8 + 0x6c),*(undefined4 *)(puVar8 + 0x70))
  ;
  *(undefined **)(puVar8 + -8) = &UNK_140001381;
  FUN_140001fc0(param_1,puVar8 + 0x40,*(undefined4 *)(puVar8 + 0x74),*(undefined4 *)(puVar8 + 0x78))
  ;
  *(undefined **)(puVar8 + -8) = &UNK_140001396;
  FUN_140002350(param_1,puVar8 + 0x40,uStack_10ac,uStack_10a8);
  if (iRam0000000140006034 != -1) {
    *(undefined **)(puVar8 + -8) = &UNK_1400013b4;
    func_0x000140002a42(param_1,(longlong)iRam0000000140006034,0);
    *(undefined **)(puVar8 + -8) = &UNK_1400013c6;
    func_0x000140002a30(param_1,aiStack_1088,0x70);
    *(undefined **)(puVar8 + -8) = &UNK_1400013cf;
    func_0x000140002710(aiStack_1088);
    if ((aiStack_1088[0] != 0x54ef630) && (aiStack_1088[0] != 0x58c7910)) {
      *(undefined **)(puVar8 + -8) = &UNK_1400013ec;
      FUN_140002600(&UNK_140004578);
    }
    if (iStack_105c != 0) {
      lVar3 = (longlong)(iRam0000000140006034 + iStack_1060);
      *(undefined **)(puVar8 + -8) = &UNK_140001410;
      func_0x000140002a42(param_1,lVar3,0);
      uVar7 = (ulonglong)iStack_105c;
      uRam00000001400060c8 = uVar7;
      if (lVar3 == -1) {
        *(undefined **)(puVar8 + -8) = &UNK_140001431;
        lVar3 = func_0x000140002a42(param_1,0,1);
      }
      *(undefined **)(puVar8 + -8) = &UNK_14000143c;
      lVar4 = func_0x000140002a3c(param_1);
      uVar6 = lVar4 - lVar3;
      if ((lVar3 < 0) || ((longlong)uVar6 < 0)) {
        uVar6 = 0;
code_r0x0001400015e5:
        *(undefined **)(puVar8 + -8) = &UNK_140001602;
        FUN_1400025d0(&UNK_1400045b8,&UNK_1400042d0,uVar6 & 0xffffffff,&UNK_1400042c0);
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      if ((uVar7 != 0) && ((0xffffffffffffffff / uVar7 == 0 || (uVar6 < uVar7))))
      goto code_r0x0001400015e5;
      *(undefined **)(puVar8 + -8) = &UNK_140001484;
      lRam00000001400060c0 = func_0x000140002982(uRam00000001400060c8);
      if (lRam00000001400060c0 == 0) {
        *(undefined **)(puVar8 + -8) = &UNK_14000161c;
        FUN_140002640(&UNK_1400045a0);
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      *(undefined **)(puVar8 + -8) = &UNK_1400014a6;
      func_0x000140002a30(param_1,lRam00000001400060c0,uRam00000001400060c8);
    }
    if ((iStack_1054 != 0) && (cRam00000001400060e0 == '\0')) {
      *(undefined **)(puVar8 + -8) = &UNK_1400014c1;
      FUN_140002940(&UNK_1400042f0);
      cRam00000001400060e0 = '\x01';
    }
    *(undefined **)(puVar8 + -8) = &UNK_1400014d4;
    FUN_140001af0(param_1,aiStack_1088);
    *(undefined **)(puVar8 + -8) = &UNK_1400014e0;
    FUN_1400018e0(param_1,aiStack_1088);
    *(undefined **)(puVar8 + -8) = &UNK_1400014ec;
    func_0x000140002988();
    lRam00000001400060c0 = 0;
  }
  *(undefined **)(puVar8 + -8) = &UNK_1400014fa;
  func_0x000140002a12();
  uVar7 = (ulonglong)*(uint *)(puVar8 + 0x68);
  if (uVar7 == 0) {
    *(undefined **)(puVar8 + -8) = &UNK_14000150c;
    func_0x000140001630(auStack_1018);
    *(undefined **)(puVar8 + -8) = &UNK_140001516;
    uVar5 = func_0x0001400029a6(0xf);
    *(undefined **)(puVar8 + -8) = &UNK_140001522;
    iVar2 = func_0x0001400029fa(auStack_1018,uVar5);
    if (((iVar2 < 1) || (uStack_ff0._1_1_ != '\x05')) || (cStack_fc7 != '\x01'))
    goto code_r0x0001400015ad;
    *(undefined **)(puVar8 + -8) = &UNK_14000154e;
    iVar2 = func_0x0001400029fa(auStack_1018,CONCAT44(auStack_1010[3],auStack_1010[2]) + 4);
    if (((iVar2 == 0) || (uStack_ff0._1_1_ != '\x04')) ||
       (uVar7 = lStack_fe8 + lStack_fe0, uVar7 == 0)) goto code_r0x0001400015ad;
  }
  *(undefined8 *)(puVar8 + 0x30) = 0xffffffffffffffff;
  *(undefined **)(puVar8 + -8) = &UNK_14000157e;
  func_0x0001400029b2(puVar8 + 0x30,&UNK_1400042c4,0,1);
  *(undefined **)(puVar8 + -8) = &UNK_140001586;
  lVar3 = func_0x0001400029be(uVar7);
  *(undefined4 *)(puVar8 + 0x20) = 0x41;
  *(longlong *)(puVar8 + 0x38) = lVar3 + 1;
  *(undefined **)(puVar8 + -8) = &UNK_1400015ad;
  func_0x0001400029b8(*(undefined8 *)(puVar8 + 0x30),0,puVar8 + 0x38,8);
code_r0x0001400015ad:
  *(undefined **)(puVar8 + -8) = &UNK_1400015bb;
  func_0x000140002a48(&UNK_1400045ac,0);
  *(undefined **)(puVar8 + -8) = &UNK_1400015ca;
  FUN_140002b40(uStack_18 ^ (ulonglong)puVar8);
  return;
}

