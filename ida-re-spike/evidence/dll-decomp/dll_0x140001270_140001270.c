// requested: 0x140001270
// resolved: FUN_140001270 @ 140001270


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001270(longlong param_1,ushort param_2,undefined8 param_3)

{
  undefined4 uVar1;
  code *pcVar2;
  char cVar3;
  short sVar4;
  int iVar5;
  uint uVar6;
  int iVar7;
  longlong lVar8;
  longlong lVar9;
  undefined8 uVar10;
  ulonglong uVar11;
  longlong lVar12;
  ulonglong uVar13;
  undefined8 uVar14;
  undefined8 uVar15;
  ulonglong uVar16;
  longlong lVar17;
  undefined1 auStack_e8 [32];
  ulonglong uStack_c8;
  uint uStack_b8;
  int iStack_b4;
  undefined8 uStack_b0;
  ushort uStack_a8;
  short sStack_a6;
  longlong lStack_a0;
  longlong lStack_98;
  longlong lStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  longlong lStack_78;
  longlong lStack_70;
  undefined1 auStack_68 [2];
  ushort uStack_66;
  ushort uStack_64;
  ushort uStack_62;
  ushort uStack_60;
  undefined2 uStack_5a;
  undefined2 uStack_58;
  undefined2 uStack_54;
  undefined2 uStack_52;
  undefined2 uStack_50;
  short sStack_4e;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_14000b040 ^ (ulonglong)auStack_e8;
  lVar17 = -1;
  uStack_b0 = 0xffffffffffffffff;
  uStack_b8 = 0;
  lStack_98 = -1;
  iStack_b4 = 0;
  lStack_90 = param_1;
  uStack_88 = param_3;
  lStack_70 = func_0x00014000593c();
  iVar5 = func_0x0001400069cc(0x14000b160,auStack_e8);
  if (iVar5 == 0) {
    uVar6 = 3;
    func_0x00014000587c(3,2,0);
    func_0x000140005942(&UNK_140007594,1);
    uVar10 = uStack_88;
    iVar5 = _stricmp(uStack_88,&UNK_1400074e8);
    if (iVar5 != 0) {
      iVar5 = _stricmp(uVar10,&UNK_140007510);
      if (iVar5 == 0) {
        uVar6 = 2;
      }
      else {
        iVar5 = _stricmp(uVar10,&UNK_140007528);
        uVar6 = (uint)(iVar5 == 0);
      }
    }
    uStack_b8 = uVar6;
    (**(code **)callui_exref)(0x19);
    uVar6 = func_0x000140005870(99);
    if ((int)uStack_b8 < 2) {
      func_0x000140005876(0x3a,uVar6 & 0xf0 | 2);
      if (uStack_b8 == 0) {
        func_0x000140005876(0xf,0x100);
        lVar8 = func_0x000140005870(0xf);
        lVar9 = func_0x000140005870(0xc);
        lVar8 = lVar9 * 0x10 + lVar8;
      }
      else {
        func_0x000140005876(0xf,0xffffffffffffffff);
        lVar8 = func_0x000140005870(0xc);
        lVar8 = lVar8 << 4;
      }
      func_0x000140005876(0x13,lVar8);
      uVar10 = func_0x000140005870(0xc);
      func_0x000140005876(0xe,uVar10);
      lVar8 = lStack_90;
      lVar9 = 0;
      uVar11 = func_0x00014000599c(lStack_90);
      lVar12 = func_0x000140005870(0x13);
      func_0x000140005876(0x14,lVar12 + uVar11);
    }
    else {
      func_0x000140005876(0x3a,uVar6 & 0xf0 | 6);
      lVar8 = lStack_90;
      func_0x000140005990(lStack_90,auStack_68,0x1c);
      if ((uStack_62 == 0) && (iVar5 = FUN_140002d50(1,&UNK_140007750), iVar5 < 1)) {
code_r0x000140001b2f:
        FUN_140003390(0);
        pcVar2 = (code *)swi(3);
        (*pcVar2)();
        return;
      }
      func_0x000140005876(0xd,uStack_5a);
      func_0x000140005876(0xe,uStack_52);
      func_0x000140005876(0x11,uStack_58);
      func_0x000140005876(0xf,uStack_54);
      uVar11 = func_0x000140005870(0xe);
      if ((0xffef < uVar11) || (uVar11 = func_0x000140005870(0xd), 0xffef < uVar11)) {
        uVar11 = func_0x000140005870(0xc);
        if (uVar11 < 0x10) {
          func_0x000140005876(0xc,0x10);
        }
        uVar11 = func_0x000140005870(0xe);
        if (0xffef < uVar11) {
          sVar4 = func_0x000140005870(0xe);
          func_0x000140005876(0xe,(longlong)sVar4);
        }
        uVar11 = func_0x000140005870(0xd);
        if (0xffef < uVar11) {
          sVar4 = func_0x000140005870(0xd);
          func_0x000140005876(0xd,(longlong)sVar4);
        }
      }
      lVar9 = func_0x000140005870(0xd);
      lVar12 = func_0x000140005870(0xc);
      func_0x000140005876(0xd,lVar12 + lVar9);
      lVar9 = func_0x000140005870(0xe);
      lVar12 = func_0x000140005870(0xc);
      func_0x000140005876(0xe,lVar12 + lVar9);
      lVar9 = func_0x000140005870(0xc);
      func_0x000140005876(0x13,lVar9 << 4);
      iVar5 = ((uint)uStack_64 * 0x20 - (uint)uStack_60) * 0x10;
      if (uStack_66 != 0) {
        iVar5 = iVar5 + (uStack_66 - 0x200);
      }
      func_0x000140005894(&uStack_b0,&UNK_140007780,0,1);
      func_0x0001400058a0(uStack_b0,auStack_68,0x1c);
      uVar6 = (uint)uStack_60;
      iVar7 = func_0x00014000599c(lVar8);
      uVar6 = iVar7 + uVar6 * -0x10;
      uVar11 = (ulonglong)uVar6;
      if ((ulonglong)(longlong)iVar5 <= (ulonglong)uVar6) {
        uVar11 = (longlong)iVar5;
      }
      if (((uStack_b8 == 2) && (uVar11 < uVar6)) &&
         (iVar5 = FUN_140002d50(1,&UNK_1400077a0,uVar6,uVar11), iVar5 < 1))
      goto code_r0x000140001b2f;
      lVar9 = func_0x000140005870(0x13);
      func_0x000140005876(0x14,lVar9 + uVar11);
      lVar9 = func_0x000140005870(0x11);
      lVar12 = func_0x000140005870(0xd);
      uVar16 = lVar9 + lVar12 * 0x10;
      uVar13 = func_0x000140005870(0x14);
      if (uVar13 < uVar16) {
        func_0x000140005876(0x14,uVar16);
      }
      FUN_1400033c0(&UNK_140007800);
      if (uStack_62 != 0) {
        func_0x0001400059a2(lVar8,uStack_50,0);
        iVar5 = 0;
        if (uStack_62 != 0) {
          do {
            func_0x000140005990(lVar8,&uStack_a8,4);
            uVar16 = (ulonglong)uStack_a8;
            sVar4 = func_0x000140005870(0xc);
            uVar16 = uVar16 + (ulonglong)(ushort)(sStack_a6 + sVar4) * 0x10;
            uVar13 = func_0x000140005870(0x14);
            if (uVar13 <= uVar16) {
              FUN_1400032d0();
              pcVar2 = (code *)swi(3);
              (*pcVar2)();
              return;
            }
            uStack_80 = 1;
            uStack_c8 = CONCAT44(uStack_c8._4_4_,0x41);
            func_0x0001400058ac(uStack_b0,uVar16,&uStack_80,8);
            iVar5 = iVar5 + 1;
          } while (iVar5 < (int)(uint)uStack_62);
        }
      }
      lVar9 = (ulonglong)uStack_60 << 4;
      if (uStack_b8 == 3) {
        iStack_b4 = FUN_1400046a0(lVar8,auStack_68);
      }
    }
    uVar10 = func_0x000140005870(0x13);
    func_0x000140005876(0x15,uVar10);
    uVar10 = func_0x000140005870(0x14);
    func_0x000140005876(0x16,uVar10);
    lVar12 = func_0x000140005870(0x13);
    uVar10 = func_0x000140005870(0x13);
    uStack_c8 = CONCAT44(uStack_c8._4_4_,1);
    func_0x00014000594e(lVar8,lVar9,uVar10,lVar12 + uVar11);
    uVar10 = uStack_b0;
    if (iStack_b4 != 2) {
      if ((uStack_b8 == 3) || ((param_2 & 1) != 0)) {
        FUN_140002fb0((int)uStack_b8 < 2,uStack_b0);
      }
      else {
        uVar14 = func_0x000140005870(0xc);
        FUN_140003180(uVar14,0,uVar10);
      }
    }
    func_0x00014000595a();
    uVar10 = func_0x000140005870(0x14);
    uVar14 = func_0x000140005870(0x13);
    uVar15 = func_0x000140005870(0xc);
    uStack_c8 = uVar11;
    FUN_140002aa0(&UNK_140007820,uVar15,uVar14,uVar10);
    if (1 < (int)uStack_b8) {
      lStack_a0 = 0;
      uVar10 = func_0x000140005870(0xf);
      uVar14 = func_0x000140005870(0xe);
      FUN_140002aa0(&UNK_140007858,uVar14,uVar10);
      if ((uStack_b8 == 2) && (lStack_a0 = FUN_1400034f0(), lStack_a0 != 0)) {
        uStack_b8 = uStack_b8 + 1;
      }
      if (uStack_b8 == 3) {
        if (iStack_b4 != 0) {
          if (iStack_b4 != 1) {
            if (iStack_b4 == 2) {
              lStack_98 = FUN_140003a70(lVar8);
              uVar10 = uStack_b0;
              uVar14 = func_0x000140005870(0xc);
              FUN_140003180(uVar14,0,uVar10);
            }
            else if (iStack_b4 == 3) {
              lStack_98 = FUN_140003ee0(lVar8,sStack_4e == 0);
            }
            goto code_r0x000140001936;
          }
          lStack_a0 = lVar8;
        }
        FUN_1400043d0(lStack_a0);
        if (iStack_b4 == 0) {
          func_0x0001400059a8(lStack_a0);
        }
      }
      else {
        lStack_78 = (longlong)(int)uStack_b8;
        uStack_c8 = CONCAT44(uStack_c8._4_4_,0x41);
        func_0x0001400058ac(uStack_b0,0xffffffffffffffff,&lStack_78,8);
      }
    }
  }
code_r0x000140001936:
  lVar8 = lStack_98;
  if (lStack_98 == -1) {
    FUN_1400033c0(&UNK_1400076f8);
    iVar5 = func_0x000140005870(5);
    if (iVar5 == 0x16) {
      lVar8 = FUN_140002500();
      if ((lVar8 == -1) || (lVar9 = func_0x0001400058e2(lVar8), lVar9 == 0))
      goto code_r0x0001400019e5;
      lVar8 = *(longlong *)(lVar9 + 0x30);
      *(undefined1 *)(lVar9 + 0x28) = 3;
      goto code_r0x0001400019a5;
    }
    if (iVar5 != 0x17) goto code_r0x0001400019e5;
    uVar10 = func_0x000140005870(0xe);
    lVar8 = func_0x0001400058ca(uVar10);
  }
  else {
    lVar9 = func_0x0001400058d0(lStack_98);
code_r0x0001400019a5:
    func_0x000140005900(lVar9,&UNK_14000771c,0);
    func_0x0001400058fa(lVar9,&UNK_140007724,0);
  }
  FUN_1400033c0(&UNK_140007730,4,lVar8);
  func_0x000140005972(lVar8);
code_r0x0001400019e5:
  lVar8 = lStack_70;
  if ((lStack_98 != -1) && (iStack_b4 == 3)) {
    uVar10 = func_0x000140005870(0xe);
    uVar10 = func_0x0001400058ca(uVar10);
    lVar9 = func_0x0001400058d0(uVar10);
    if (lVar9 != 0) {
      func_0x00014000596c(lVar9,*(undefined4 *)(lVar8 + 0x54),*(undefined8 *)(lVar9 + 0x30));
    }
  }
  lVar9 = func_0x000140005870(0xf);
  if (lVar9 != -1) {
    lVar17 = func_0x000140005870(0xf);
    uVar10 = func_0x000140005870(0xe);
    lVar9 = func_0x0001400058c4(uVar10);
    lVar17 = lVar9 * 0x10 + lVar17;
  }
  func_0x000140005876(0x10,lVar17);
  lVar17 = func_0x000140005870(0xf);
  if (lVar17 != -1) {
    if ((int)uStack_b8 < 2) {
      uVar10 = func_0x000140005870(0xe);
      lVar17 = func_0x0001400058ca(uVar10);
    }
    else {
      cVar3 = func_0x000140005870(0x34);
      if (cVar3 == '\x04') {
        uVar1 = *(undefined4 *)(lVar8 + 0x54);
        uVar10 = func_0x000140005870(0x10);
        lVar17 = func_0x000140005960(uVar10,uVar1);
      }
      else {
        lVar17 = func_0x000140005870(0xc);
        lVar17 = lVar17 + -0x10;
      }
    }
    uVar1 = *(undefined4 *)(lVar8 + 0x54);
    uVar10 = func_0x000140005870(0x10);
    uStack_c8 = CONCAT71(uStack_c8._1_7_,1);
    func_0x000140005966(uVar10,uVar1,lVar17,4);
  }
  iVar5 = func_0x000140005870(5);
  if (iVar5 == 0x17) {
    func_0x000140005876(0x17,0x100);
  }
  FUN_140005b40(uStack_48 ^ (ulonglong)auStack_e8);
  return;
}

