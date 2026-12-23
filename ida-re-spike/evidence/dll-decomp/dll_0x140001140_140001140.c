// requested: 0x140001140
// resolved: FUN_140001140 @ 140001140


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001140(undefined8 param_1,undefined2 param_2,undefined8 param_3)

{
  char *pcVar1;
  undefined4 uVar2;
  code *pcVar3;
  undefined1 uVar4;
  char cVar5;
  int iVar6;
  uint uVar7;
  longlong lVar8;
  undefined8 uVar9;
  longlong *plVar10;
  ulonglong uVar11;
  longlong lVar12;
  ulonglong uVar13;
  longlong lVar14;
  undefined8 uVar15;
  undefined *puVar16;
  bool bVar17;
  undefined1 auStack_518 [32];
  undefined8 uStack_4f8;
  undefined1 *puStack_4e8;
  ulonglong uStack_4e0;
  undefined8 uStack_4d8;
  undefined *puStack_4d0;
  longlong lStack_4c8;
  undefined8 uStack_4c0;
  ulonglong uStack_4b8;
  undefined4 uStack_4b0;
  char cStack_4ac;
  int aiStack_480 [2];
  undefined8 uStack_478;
  undefined8 uStack_470;
  undefined8 uStack_468;
  char acStack_439 [1025];
  ulonglong uStack_38;
  
  uStack_38 = _DAT_140014080 ^ (ulonglong)auStack_518;
  lVar8 = func_0x00014000d5e2();
  uVar9 = func_0x00014000d5e8();
  uRam00000001400141d8 = param_2;
  func_0x00014000d5ee(&UNK_14000f704,1);
  puStack_4e8 = (undefined1 *)0x0;
  uStack_4e0 = 0;
  uStack_4d8 = 0;
  puStack_4d0 = (undefined *)0x0;
  lStack_4c8 = 0;
  uStack_4c0 = 0;
  uStack_4b8 = 0;
  uStack_4b0 = 0;
  cStack_4ac = '\0';
  iVar6 = func_0x00014000e7e8(param_3,&UNK_14000f540);
  FUN_140006c50(iVar6 == 0);
  func_0x00014000d4f2(0x140014038,0,0,1);
  func_0x00014000d4f2(0x140014040,0,0,1);
  func_0x00014000d4f2(0x140014048,0,0,1);
  func_0x00014000d4f2(0x140014050,0,0,1);
  func_0x00014000d4f2(0x140014070,0,0,1);
  func_0x00014000d4f2(0x140014068,0,0,1);
  func_0x00014000d4f2(0x140014058,0,0,1);
  func_0x00014000d4f2(0x140014060,0,0,1);
  func_0x00014000d4ec(3,2,0);
  func_0x00014000d4e6(0x13,0x10000);
  func_0x00014000d4e6(0x14,0x10000);
  lRam0000000140014280 = func_0x00014000d4da(0x13);
  uRam0000000140014298 = func_0x00014000d660(param_1);
  func_0x00014000d666(param_1,0,0);
  do {
    lRam0000000140014278 = func_0x00014000d666(param_1,0,1);
    cVar5 = FUN_14000c530(&puStack_4e8,param_1);
    uVar7 = uStack_4b0;
    while( true ) {
      uStack_4b0 = uVar7;
      if (cVar5 == '\0') goto code_r0x000140001363;
      uStack_4b0._2_1_ = (byte)(uVar7 >> 0x10);
      if (uStack_4b0._2_1_ != 0xaa) break;
      lRam0000000140014278 = func_0x00014000d666(param_1,0,1);
      cVar5 = FUN_14000c530(&puStack_4e8);
      uVar7 = uStack_4b0;
    }
    if (((uStack_4b0._2_1_ & 0xfe) == 0x8a) || (bVar17 = uStack_4b0._2_1_ == 4, bVar17)) {
      do {
        uStack_4b0 = uVar7;
        iVar6 = func_0x00014000d65a(param_1);
        uVar7 = uStack_4b0;
      } while (iVar6 == 0);
      if (iVar6 != -1) {
        func_0x00014000d666(param_1,0xffffffffffffffff,1);
      }
    }
    if (uStack_4b0._3_1_ != '\0') {
      cVar5 = (char)(uStack_4b0 >> 8) + (char)uStack_4b0 + uStack_4b0._2_1_;
      uVar11 = 0;
      if (uStack_4e0 != 0) {
        do {
          cVar5 = cVar5 + puStack_4e8[uVar11];
          uVar11 = uVar11 + 1;
        } while (uVar11 < uStack_4e0);
      }
      if (((char)(uStack_4b0._3_1_ + cVar5) != '\0') && (cRam000000014001434c == '\0')) {
        cRam000000014001434c = '\x01';
        iVar6 = FUN_1400061d0(1,&UNK_14000f5b8,lRam0000000140014278);
        if (iVar6 < 1) {
code_r0x000140001363:
          if (cRam00000001400141d0 != '\0') {
            FUN_14000cd10(cRam00000001400141d0,0);
          }
          func_0x00014000d666(param_1,0,0);
          iVar6 = FUN_14000b4a0(param_1,&puStack_4e8,2,0x140014278);
          break;
        }
      }
    }
    if (((uStack_4b0._2_1_ == -0xd) && (lRam0000000140014278 == 0)) && (4 < (ushort)uStack_4b0)) {
      uStack_4b8 = 1;
      if (uStack_4e0 < 5) {
        if (cStack_4ac == '\0') {
          FUN_14000ad80(&UNK_14000f618);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        uStack_478 = 0;
        uStack_470 = 0;
        uStack_468 = 0;
        func_0x000140002f20(&uStack_478);
        func_0x00014000e7be(&uStack_478,&UNK_140012520);
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      uStack_4b8 = 5;
      func_0x00014000d666(param_1,*(undefined4 *)(puStack_4e8 + 1),1);
      aiStack_480[0] = 0;
      func_0x00014000d654(param_1,aiStack_480,4);
      if (aiStack_480[0] != 0) {
        func_0x00014000d666(param_1,aiStack_480[0],0);
      }
    }
    iRam000000014001428c = iRam000000014001428c + 1;
    uVar7 = (uStack_4b0 >> 0x10 & 0xff) - 0x80;
    if (uVar7 < 0x4b) {
                    /* WARNING: Could not recover jumptable at 0x000140001546. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      (*(code *)(IMAGE_DOS_HEADER_140000000.e_magic +
                *(uint *)(&UNK_140002ba0 + (ulonglong)(byte)(&UNK_140002bdc)[(int)uVar7] * 4)))
                (IMAGE_DOS_HEADER_140000000.e_magic +
                 *(uint *)(&UNK_140002ba0 + (ulonglong)(byte)(&UNK_140002bdc)[(int)uVar7] * 4),
                 uStack_4e0,puStack_4e8);
      return;
    }
  } while( true );
joined_r0x00014000139e:
  if (iVar6 == 0) goto code_r0x0001400021f6;
  switch(uStack_4b0 >> 0x10 & 0xff) {
  case 0x8a:
  case 0x8b:
    goto code_r0x0001400021f6;
  case 0x9c:
  case 0x9d:
    FUN_14000b790(&puStack_4e8,FUN_140006590);
    break;
  case 0xa0:
  case 0xa1:
  case 0xa2:
  case 0xa3:
    FUN_14000c880(&puStack_4e8);
    break;
  case 0xc2:
  case 0xc3:
    FUN_14000bca0(&puStack_4e8,1,&uStack_478);
  }
  iVar6 = FUN_14000b4a0(param_1,&puStack_4e8,2,0x140014278);
  goto joined_r0x00014000139e;
code_r0x0001400021f6:
  FUN_140005b50(uVar9);
  FUN_140004520(lRam0000000140014280,1,&UNK_14000f5a1);
  uRam00000001400142f4 = 0;
  uRam00000001400142f8 = 0;
  uRam00000001400142d8 = 0xffffffffffffffff;
  func_0x00014000d666(param_1,0,0);
  iVar6 = FUN_14000b4a0(param_1,&puStack_4e8,2,0x140014278);
  uVar7 = uStack_4b0;
  while (iVar6 != 0) {
    uStack_4b0._2_1_ = (byte)(uVar7 >> 0x10);
    uVar4 = uStack_4b0._2_1_;
    uStack_4b0 = uVar7;
    switch(uStack_4b0._2_1_) {
    case 0x6e:
    case 0x70:
    case 0x72:
    case 0x74:
    case 0x76:
    case 0x78:
    case 0x7a:
    case 0x7c:
    case 0x7e:
    case 0x80:
    case 0x82:
    case 0x84:
    case 0x86:
    case 0x8c:
    case 0x8e:
    case 0x90:
    case 0x91:
    case 0x92:
    case 0x96:
    case 0x98:
    case 0x99:
    case 0x9a:
    case 0x9e:
    case 0xa4:
    case 0xa8:
    case 0xaa:
    case 0xb0:
    case 0xb4:
    case 0xb6:
    case 0xb7:
    case 0xb8:
    case 0xbc:
    case 0xca:
    case 0xf0:
      break;
    default:
      iVar6 = FUN_1400061d0(1,&UNK_14000f820,uVar4,lRam0000000140014278);
      goto code_r0x0001400024c6;
    case 0x88:
      if (uStack_4b8 < uStack_4e0) {
        uVar11 = uStack_4b8 + 1;
        if ((uStack_4e0 < uVar11) || (uVar11 < uStack_4b8)) {
          if (cStack_4ac != '\0') {
            uStack_478 = 0;
            uStack_470 = 0;
            uStack_468 = 0;
            func_0x000140002f20(&uStack_478);
            func_0x00014000e7be(&uStack_478,&UNK_140012520);
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
code_r0x000140002916:
          FUN_14000ad80(&UNK_14000f618);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        if ((uStack_4e0 < uStack_4b8 + 2) || (uStack_4b8 + 2 < uVar11)) {
          uStack_4b8 = uVar11;
          if (cStack_4ac != '\0') {
            uStack_478 = 0;
            uStack_470 = 0;
            uStack_468 = 0;
            func_0x000140002f20(&uStack_478);
            func_0x00014000e7be(&uStack_478,&UNK_140012520);
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          goto code_r0x000140002916;
        }
        uVar13 = uStack_4b8 + 2;
        cVar5 = puStack_4e8[uVar11];
        if (cVar5 == -0x60) {
          uStack_4b8 = uStack_4b8 + 3;
          if ((uStack_4e0 < uStack_4b8) || (uStack_4b8 < uVar13)) {
            uStack_4b8 = uVar13;
            if (cStack_4ac != '\0') {
              uStack_478 = 0;
              uStack_470 = 0;
              uStack_468 = 0;
              func_0x000140002f20(&uStack_478);
              func_0x00014000e7be(&uStack_478,&UNK_140012520);
              pcVar3 = (code *)swi(3);
              (*pcVar3)();
              return;
            }
            goto code_r0x000140002916;
          }
          if (puStack_4e8[uVar13] == '\x03') {
            FUN_14000a440(&puStack_4e8);
            uVar7 = uStack_4b0;
          }
        }
        else if (cVar5 == -0x58) {
          uStack_4b8 = uVar13;
          FUN_14000d380(&UNK_140010930,&puStack_4e8);
          uVar7 = uStack_4b0;
        }
        else {
          uStack_4b8 = uVar13;
          if (cVar5 == -0x57) {
            FUN_14000d380(&UNK_140010938,&puStack_4e8);
            uVar7 = uStack_4b0;
          }
        }
      }
      break;
    case 0x8a:
    case 0x8b:
      FUN_14000ae90(uVar9,&puStack_4e8);
      uVar7 = uStack_4b0;
      goto code_r0x00014000253b;
    case 0x94:
    case 0x95:
      FUN_14000a5f0(uVar9,&puStack_4e8);
      uVar7 = uStack_4b0;
      break;
    case 0x9c:
    case 0x9d:
      FUN_14000b790(&puStack_4e8,FUN_14000d2e0);
      uVar7 = uStack_4b0;
      break;
    case 0xa0:
    case 0xa1:
    case 0xa2:
    case 0xa3:
      FUN_140009070(&puStack_4e8);
      uVar7 = uStack_4b0;
      break;
    case 0xa6:
    case 0xf1:
      goto code_r0x00014000253b;
    case 0xb2:
    case 0xb3:
      FUN_140006290(uVar9,&puStack_4e8);
      uVar7 = uStack_4b0;
      break;
    case 0xba:
    case 0xbb:
      iVar6 = FUN_1400061d0(1,&UNK_14000f730,lRam0000000140014278);
      goto code_r0x0001400024c6;
    case 0xc0:
      iVar6 = FUN_1400061d0(1,&UNK_14000f790,lRam0000000140014278);
code_r0x0001400024c6:
      uVar7 = uStack_4b0;
      if (iVar6 < 1) goto code_r0x00014000253b;
      break;
    case 0xc2:
    case 0xc3:
      FUN_140007360(uVar9,&puStack_4e8);
      uVar7 = uStack_4b0;
      break;
    case 0xc4:
    case 0xc5:
      FUN_14000a7d0(uVar9,&puStack_4e8);
      uVar7 = uStack_4b0;
      break;
    case 0xc6:
      FUN_140005300(&puStack_4e8);
      uVar7 = uStack_4b0;
      break;
    case 200:
    case 0xc9:
      FUN_14000afe0(uVar9,&puStack_4e8);
      uVar7 = uStack_4b0;
      break;
    case 0xcc:
      if (uStack_4e0 == 0) {
        lStack_4c8 = 0;
      }
      else {
        uStack_4b8 = 0;
        if (uStack_4e0 == 0) {
          if (cStack_4ac != '\0') {
            uStack_478 = 0;
            uStack_470 = 0;
            uStack_468 = 0;
            func_0x000140002f20(&uStack_478);
            func_0x00014000e7be(&uStack_478,&UNK_140012520);
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          goto code_r0x000140002916;
        }
        uStack_4b8 = 1;
        FUN_140009980(&puStack_4e8,&puStack_4d0,*puStack_4e8);
      }
      puVar16 = &UNK_140010a84;
      if (lStack_4c8 != 0) {
        puVar16 = puStack_4d0;
      }
      FUN_1400044f0(lRam0000000140014280,1,&UNK_14000f7e8,puVar16);
      uVar7 = uStack_4b0;
      break;
    case 0xce:
      FUN_140009da0(lRam0000000140014280,&UNK_14000f800,&puStack_4e8);
      uVar7 = uStack_4b0;
    }
    uStack_4b0 = uVar7;
    iVar6 = FUN_14000b4a0(param_1,&puStack_4e8,2,0x140014278);
    uVar7 = uStack_4b0;
  }
code_r0x00014000253b:
  uStack_4b0 = uVar7;
  FUN_140009070(0);
  plVar10 = (longlong *)func_0x00014000d55e();
  do {
    if (plVar10 == (longlong *)0x0) {
      func_0x00014000d636(uRam0000000140014290);
      lVar12 = func_0x00014000d4da(0xe);
      if (lVar12 != -1) {
        lVar12 = func_0x00014000d4da(0xf);
        uVar9 = func_0x00014000d4da(0xe);
        lVar14 = func_0x00014000d546(uVar9);
        func_0x00014000d4e6(0x10,lVar12 + lVar14 * 0x10);
        uVar9 = uRam0000000140014290;
        uVar2 = *(undefined4 *)(lVar8 + 0x54);
        uVar15 = func_0x00014000d4da(0x10);
        uStack_4f8 = CONCAT71(uStack_4f8._1_7_,1);
        func_0x00014000d630(uVar15,uVar2,uVar9,4);
      }
      func_0x00014000d4f8(0x140014038);
      func_0x00014000d4f8(0x140014040);
      func_0x00014000d4f8(0x140014048);
      func_0x00014000d4f8(0x140014050);
      func_0x00014000d4f8(0x140014070);
      func_0x00014000d4f8(0x140014068);
      func_0x00014000d4f8(0x140014058);
      func_0x00014000d4f8(0x140014060);
      func_0x00014000d600();
      if (puStack_4d0 != (undefined *)0x0) {
        lStack_4c8 = 0;
        func_0x00014000d49e();
        puStack_4d0 = (undefined *)0x0;
        uStack_4c0 = 0;
      }
      if (puStack_4e8 != (undefined1 *)0x0) {
        uStack_4e0 = 0;
        func_0x00014000d49e();
      }
      FUN_14000ddf0(uStack_38 ^ (ulonglong)auStack_518);
      return;
    }
    if (((char)plVar10[0x17] == '\0') || ((byte)((char)plVar10[0x17] - 2U) < 2)) {
      cVar5 = func_0x00014000d5a0(*plVar10);
      if ((cVar5 == '\0') &&
         ((uVar11 = func_0x00014000d59a(*plVar10,4), (uVar11 >> 0xe & 1) == 0 &&
          (lVar12 = func_0x00014000d594(*plVar10,plVar10[1],&UNK_140009d80,0), lVar12 != -1)))) {
        *(ushort *)((longlong)plVar10 + 0x2c) = *(ushort *)((longlong)plVar10 + 0x2c) | 3;
        plVar10[4] = *plVar10;
        func_0x00014000d564(*plVar10,lVar12,1);
        if (*plVar10 == lRam0000000140014280) {
          lRam0000000140014280 = lVar12;
        }
      }
      cVar5 = func_0x00014000d5a0(*plVar10);
      if ((cVar5 != '\0') &&
         (cVar5 = func_0x00014000d504(uRam0000000140014068,*plVar10,0x44), cVar5 == 'U')) {
        uVar11 = func_0x00014000d5ca(*plVar10,0,1);
        if (uVar11 < 0x400) {
          if (uVar11 < 2) goto code_r0x00014000268f;
        }
        else {
          uVar11 = 0x3ff;
        }
        uStack_4f8 = 0;
        uVar13 = func_0x00014000d5be(acStack_439 + 1,uVar11,*plVar10);
        if (uVar13 == uVar11) {
          if (0x3ff < uVar11) {
            FUN_14000db3c();
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          acStack_439[uVar11 + 1] = '\0';
          do {
            uVar13 = uVar11 - 1;
            if (uVar13 == 0) goto code_r0x00014000268f;
            pcVar1 = acStack_439 + uVar11;
            uVar11 = uVar13;
          } while (*pcVar1 != '\0');
          if ((1 < uVar13) && (cVar5 = func_0x00014000d4ce(acStack_439 + 1), cVar5 != '\0')) {
            FUN_1400044f0(*plVar10,1,&UNK_14000f878);
          }
        }
      }
    }
code_r0x00014000268f:
    plVar10 = (longlong *)func_0x00014000d558(*plVar10);
  } while( true );
}

