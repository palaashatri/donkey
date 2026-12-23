// requested: 0x140001160
// resolved: FUN_140001160 @ 140001160


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001160(undefined8 param_1)

{
  code *pcVar1;
  undefined1 uVar2;
  ushort uVar3;
  short sVar4;
  ushort uVar5;
  ushort uVar6;
  uint uVar7;
  int iVar8;
  int iVar9;
  longlong lVar10;
  ulonglong uVar11;
  undefined8 uVar12;
  undefined8 uVar13;
  longlong lVar14;
  undefined *puVar15;
  undefined *puVar16;
  ushort *puVar17;
  uint uVar18;
  ulonglong uVar19;
  longlong lVar20;
  int iVar21;
  bool bVar22;
  undefined1 auStack_1b8 [32];
  undefined *puStack_198;
  undefined8 uStack_190;
  ushort auStack_188 [2];
  ushort auStack_184 [2];
  ushort auStack_180 [4];
  uint *puStack_178;
  ushort auStack_170 [2];
  ushort auStack_16c [2];
  ushort auStack_168 [2];
  ushort auStack_164 [2];
  ulonglong uStack_160;
  int aiStack_158 [2];
  undefined8 *puStack_150;
  ushort auStack_148 [4];
  undefined8 uStack_140;
  ulonglong uStack_138;
  undefined *puStack_130;
  longlong lStack_128;
  undefined8 uStack_120;
  ulonglong uStack_118;
  ulonglong uStack_110;
  undefined8 uStack_108;
  undefined8 uStack_100;
  undefined8 uStack_f8;
  undefined2 uStack_f0;
  undefined4 uStack_ee;
  undefined8 uStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  undefined8 uStack_d0;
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
  undefined1 uStack_60;
  undefined4 uStack_5c;
  undefined2 uStack_58;
  undefined1 uStack_56;
  undefined4 uStack_55;
  undefined1 uStack_51;
  undefined4 uStack_50;
  undefined1 auStack_4c [8];
  undefined4 uStack_44;
  undefined1 uStack_40;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_140006040 ^ (ulonglong)auStack_1b8;
  func_0x000140002222(&UNK_1400042f0,1);
  puStack_178 = (uint *)0x0;
  puStack_150 = (undefined8 *)0x0;
  lVar10 = FUN_1400020d0(3000,&puStack_178,&puStack_150);
  if (((lVar10 != 0) || (puStack_178 == (uint *)0x0)) || (puStack_150 == (undefined8 *)0x0)) {
    FUN_140001fc0(&UNK_140004308);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  uStack_108 = 0;
  uStack_100 = 0;
  uStack_f8 = 0;
  uStack_f0 = 0;
  uStack_ee = 0;
  uStack_5c = 0xffffffff;
  uStack_e0 = _UNK_140004420;
  uStack_d8 = _UNK_140004428;
  uStack_d0 = _UNK_140004420;
  uStack_c8 = _UNK_140004428;
  uStack_c0 = _UNK_140004420;
  uStack_b8 = _UNK_140004428;
  uStack_b0 = _UNK_140004420;
  uStack_a8 = _UNK_140004428;
  uStack_a0 = _UNK_140004420;
  uStack_98 = _UNK_140004428;
  uStack_90 = _UNK_140004420;
  uStack_88 = _UNK_140004428;
  uStack_80 = _UNK_140004420;
  uStack_78 = _UNK_140004428;
  uStack_70 = _UNK_140004420;
  uStack_68 = _UNK_140004428;
  lVar10 = func_0x0001400021aa(0xc);
  uStack_118 = lVar10 << 4;
  func_0x000140002258(param_1,0x20,0);
  func_0x000140002246(param_1,auStack_16c,2);
  func_0x000140002246(param_1,puStack_178 + 2,2);
  if (((auStack_16c[0] & 1) == 0) && (0xff < auStack_16c[0])) {
    func_0x0001400021b0(0xf,auStack_16c[0]);
  }
  else {
    auStack_16c[0] = 0;
  }
  func_0x000140002258(param_1,0x28,0);
  func_0x000140002246(param_1,auStack_170,2);
  if (((auStack_170[0] & 1) == 0) &&
     (uVar19 = (ulonglong)auStack_170[0], uVar11 = func_0x000140002252(param_1), uVar19 <= uVar11))
  {
    if (auStack_170[0] < 0x201) goto code_r0x000140001320;
    uVar3 = (ushort)puStack_178[2];
    uVar11 = (ulonglong)uVar3;
    if (((int)(auStack_170[0] - 0x200) <= (int)(uint)uVar3) || (uVar3 < 0x101))
    goto code_r0x000140001320;
    if (0x200 < uVar3) goto code_r0x00014000132a;
  }
  else {
    auStack_170[0] = 0;
code_r0x000140001320:
    *(undefined2 *)(puStack_178 + 2) = 0x200;
code_r0x00014000132a:
    uVar11 = 0x200;
  }
  if ((auStack_16c[0] == 0) || ((ushort)puStack_178[2] <= auStack_16c[0])) {
    uStack_110 = (ulonglong)(ushort)puStack_178[2];
  }
  else {
    uVar3 = 0x200;
    if (auStack_16c[0] < 0x200) {
      uVar3 = auStack_16c[0];
    }
    uStack_110 = (ulonglong)uVar3;
    uVar11 = uStack_110;
  }
  uStack_110 = uStack_110 + uStack_118;
  uVar12 = func_0x0001400021aa(0xc);
  func_0x0001400021b0(0xe,uVar12);
  puStack_198 = (undefined *)CONCAT44(puStack_198._4_4_,1);
  func_0x000140002228(param_1,0,uStack_118,uStack_110);
  uStack_60 = 0xc;
  uVar12 = func_0x0001400021aa(0xc);
  uStack_e8 = func_0x0001400021d4(uVar12);
  func_0x0001400021da(&uStack_118,&UNK_140004330,0,1);
  lVar10 = func_0x0001400021aa(0xf);
  if (lVar10 == -1) {
    func_0x000140002216(uStack_118 + 0x20,0x10000000,2,0xffffffffffffffff);
  }
  else {
    FUN_140002100(uStack_118 + 0x20,0);
  }
  func_0x000140002216(uStack_118 + 0x22,0x10000000,2,0xffffffffffffffff);
  func_0x000140002216(uStack_118 + 0x24,0x10000000,2,0xffffffffffffffff);
  func_0x000140002216(uStack_118 + 0x26,0x10000000,2,0xffffffffffffffff);
  func_0x000140002216(uStack_118 + 0x28,0x10000000,2,0xffffffffffffffff);
  uVar3 = func_0x000140002210(uStack_118 + 0x34);
  uVar19 = uStack_118;
  auStack_180[0] = uVar3;
  if (uStack_118 < uStack_118 + 0x20) {
    do {
      sVar4 = func_0x000140002210(uVar19);
      if (sVar4 == 0) {
        func_0x00014000220a(uVar19);
        func_0x00014000220a(uVar19 + 1);
      }
      else {
        func_0x000140002216(uVar19,0x10000000,2,0xffffffffffffffff);
      }
      uVar19 = uVar19 + 2;
    } while (uVar19 < uStack_118 + 0x20);
  }
  uVar19 = uStack_118 + 0x2a;
  if (uVar19 < uStack_110) {
    do {
      sVar4 = func_0x000140002210(uVar19);
      if (sVar4 == 0) {
        func_0x00014000220a(uVar19);
        func_0x00014000220a(uVar19 + 1);
      }
      else {
        func_0x000140002216(uVar19,0x10000000,2,0xffffffffffffffff);
      }
      uVar19 = uVar19 + 2;
    } while (uVar19 < uStack_110);
  }
  uStack_138 = (ulonglong)(ushort)puStack_178[2];
  if (uStack_110 != uStack_138 + uStack_118) {
    uVar12 = func_0x0001400021aa(0xc);
    uVar19 = uStack_110;
    uVar18 = puStack_178[2];
    uVar13 = func_0x000140002258(param_1,0,1);
    lVar10 = ((ushort)uVar18 - uVar11) + uVar19;
    puStack_198 = (undefined *)CONCAT44(puStack_198._4_4_,1);
    func_0x000140002228(param_1,uVar11,uVar19,lVar10);
    uStack_190 = (undefined *)((ulonglong)uStack_190._4_4_ << 0x20);
    puStack_198 = &UNK_140004338;
    func_0x0001400021e0(uVar12,uVar19,lVar10,0);
    func_0x000140002258(param_1,uVar13,0);
    uStack_110 = uStack_110 + ((ushort)puStack_178[2] - uVar11);
    *(short *)(puStack_178 + 2) = (short)uVar11;
    uVar3 = auStack_180[0];
  }
  uVar11 = uStack_138;
  uVar18 = (uint)uVar3;
  uVar5 = func_0x000140002210(uStack_118 + 0x24);
  if ((uVar5 >> 9 & 1) != 0) {
    if (uVar3 == 0) {
      func_0x000140002258(param_1,uVar11,0);
      uVar18 = 0;
      puVar17 = (ushort *)&UNK_1400042f8;
      do {
        func_0x000140002246(param_1,auStack_188,2);
        if (auStack_188[0] != *puVar17) goto code_r0x0001400016df;
        uVar18 = uVar18 + 1;
        puVar17 = puVar17 + 1;
      } while (uVar18 < 6);
      func_0x000140002246(param_1,auStack_188,2);
      uVar18 = (uint)uVar11 & 0xffff;
      if ((uint)auStack_188[0] == uVar18 + 0x3e) {
        func_0x000140002258(param_1,uVar18 + 0x40,0);
        func_0x000140002246(param_1,auStack_188,2);
        if ((auStack_188[0] == 0x88fe) &&
           (func_0x000140002246(param_1,auStack_188,2), auStack_188[0] == 0xfb00)) {
          uVar18 = (uint)uVar11 + 0x44;
          FUN_140002150(&UNK_140004368);
          goto code_r0x0001400016f8;
        }
      }
code_r0x0001400016df:
      puVar15 = &UNK_140004340;
    }
    else {
      func_0x000140002258(param_1,uVar18,0);
code_r0x0001400016f8:
      func_0x000140002246(param_1,auStack_168,2);
      if (((auStack_168[0] != 0) && ((auStack_168[0] & 1) == 0)) &&
         (auStack_168[0] < auStack_170[0])) {
        FUN_140002090(&UNK_1400043c0);
        uStack_140 = 0xffffffffffffffff;
        func_0x0001400021bc(&uStack_140,0,0,1);
        lVar10 = func_0x0001400021aa(0xc);
        func_0x0001400021b0(0xe,lVar10 + 2);
        uVar12 = func_0x0001400021aa(0xe);
        uStack_110 = uStack_110 + 0x20;
        uStack_190 = &UNK_1400043dc;
        puStack_198 = (undefined *)CONCAT44(puStack_198._4_4_,(int)(uVar11 & 0xffff));
        FUN_140001ff0(param_1,uStack_110,(ulonglong)auStack_168[0] - (uVar11 & 0xffff),uVar12);
        lVar10 = func_0x0001400021aa(0xc);
        lVar14 = func_0x0001400021aa(0xe);
        func_0x0001400021f2(lVar14 << 4,lVar10 << 4);
        auStack_184[0] = auStack_168[0];
        auStack_180[0] = 0;
        auStack_188[0] = 0;
        uVar3 = 0;
        uStack_58 = _UNK_1400043e4;
        uStack_56 = UNK_1400043e6;
        uStack_55 = 0;
        uStack_51 = 0;
        aiStack_158[0] = 6;
        if (auStack_168[0] != 0x95f) {
          do {
            if (auStack_184[0] == auStack_180[0]) {
              uVar3 = uVar3 + 1;
            }
            else {
              auStack_188[0] = auStack_188[0] + 1;
              uVar3 = 1;
              auStack_180[0] = auStack_184[0];
            }
            uVar5 = auStack_188[0];
            puStack_198._0_4_ = (uint)uVar3;
            func_0x000140002198(&uStack_56,6,&UNK_1400043e8,auStack_188[0]);
            func_0x000140002246(param_1,auStack_148,2);
            func_0x000140002246(param_1,auStack_164,2);
            auStack_164[0] = auStack_164[0] << 1;
            uVar7 = func_0x0001400021aa(0x14);
            uVar7 = (auStack_184[0] & 0xf) + 0x10 + (uVar7 & 0xfffffff0);
            uVar6 = (short)(uVar7 >> 4) - (auStack_184[0] >> 4);
            puStack_198._0_4_ = (uint)auStack_148[0] * 0x200 + 2;
            uStack_190 = &UNK_1400043f4;
            FUN_140001ff0(param_1,uVar7 + 2,(ulonglong)auStack_164[0] - 2,uVar6);
            lVar10 = func_0x0001400021aa(0xc);
            lVar14 = (ulonglong)uVar6 << 4;
            func_0x0001400021f2(lVar14,lVar10 << 4);
            lVar10 = func_0x0001400021aa(0xe);
            func_0x0001400021f2(lVar14,lVar10 << 4);
            lVar10 = func_0x0001400021e6(uVar7 + 2);
            *(ulonglong *)(lVar10 + 0x20) = (ulonglong)CONCAT22(uVar5,uVar3);
            func_0x0001400021f8(lVar10,&uStack_58,0);
            iVar8 = aiStack_158[0];
            uStack_160 = (ulonglong)(uVar7 - auStack_184[0]);
            puStack_198 = (undefined *)CONCAT44(puStack_198._4_4_,0x41);
            func_0x0001400021ce(uStack_140,(longlong)aiStack_158[0],&uStack_160,8);
            func_0x000140002246(param_1,auStack_184,2);
            uVar18 = (uint)(ushort)((short)uVar18 + 6);
            aiStack_158[0] = iVar8 + 6;
          } while (auStack_184[0] != 0x95f);
          uVar11 = uStack_138;
        }
        uVar5 = (ushort)uVar18;
        *(ushort *)(puStack_178 + 1) = uVar5;
        while (auStack_184[0] == 0x95f) {
          func_0x000140002246(param_1,aiStack_158,2);
          func_0x000140002246(param_1,auStack_180,2);
          func_0x000140002246(param_1,auStack_188,2);
          lVar10 = func_0x0001400021c8(uStack_140,auStack_180[0],0x41);
          uStack_160 = (ulonglong)auStack_188[0] + lVar10;
          puStack_198 = (undefined *)CONCAT44(puStack_198._4_4_,0x41);
          func_0x0001400021ce(*puStack_150,uVar18 & 0xffff,&uStack_160,8);
          func_0x000140002246(param_1,auStack_184,2);
          uVar5 = (short)uVar18 + 8;
          uVar18 = (uint)uVar5;
        }
        *(ushort *)((longlong)puStack_178 + 6) = uVar5 - 8;
        func_0x0001400021c2(&uStack_140);
        lVar10 = ((ushort)puStack_178[1] - uVar11) + uStack_110;
        aiStack_158[0] =
             ((uint)*(ushort *)((longlong)puStack_178 + 6) - (uint)(ushort)puStack_178[1]) + 8;
        lVar20 = (longlong)aiStack_158[0];
        lVar14 = lVar10 + lVar20;
        func_0x0001400021ec(uStack_110,lVar14,1);
        uVar12 = func_0x0001400021e6(lVar14);
        func_0x0001400021f8(uVar12,&UNK_1400043f8,0);
        uVar18 = puStack_178[1];
        lVar14 = func_0x0001400021aa(0xc);
        uVar11 = lVar10 - 0x10;
        uStack_160 = uVar11;
        uVar12 = func_0x000140002258(param_1,0,1);
        uVar19 = uStack_160;
        lVar20 = uVar11 + lVar20;
        puStack_198 = (undefined *)CONCAT44(puStack_198._4_4_,1);
        func_0x000140002228(param_1,(short)uVar18,uStack_160,lVar20);
        uStack_190 = (undefined *)((ulonglong)uStack_190 & 0xffffffff00000000);
        puStack_198 = &UNK_140004400;
        func_0x0001400021e0(lVar14 + 1,uVar19,lVar20,0);
        func_0x000140002258(param_1,uVar12,0);
        iVar8 = func_0x0001400021aa(0xc);
        *puStack_178 = iVar8 * 0x10 + 0x10;
        uVar12 = func_0x0001400021e6(uVar19);
        func_0x0001400021f8(uVar12,&UNK_140004408,0);
        iVar8 = aiStack_158[0];
        uStack_50 = 0x5f6c63;
        auStack_4c = (undefined1  [8])0x0;
        uStack_44 = 0;
        uStack_40 = 0;
        iVar21 = 0;
        if (0 < aiStack_158[0]) {
          do {
            uVar18 = func_0x0001400021c8(*puStack_150,
                                         (longlong)(int)((uint)(ushort)puStack_178[1] + iVar21),0x41
                                        );
            puStack_130 = (undefined *)0x0;
            lStack_128 = 0;
            uStack_120 = 0;
            uVar11 = (ulonglong)uVar18;
            uVar12 = func_0x0001400021e6(uVar18);
            func_0x0001400021fe(&puStack_130,uVar12,0);
            puVar15 = puStack_130;
            auStack_4c[6] = 0;
            bVar22 = lStack_128 != 0;
            puVar16 = &UNK_14000441d;
            if (lStack_128 != 0) {
              puVar16 = puStack_130;
            }
            iVar9 = func_0x000140003124(puVar16,(longlong)&uStack_50 + 3);
            if (iVar9 == 0) {
              uVar3 = uVar3 + 1;
            }
            else {
              uVar3 = 1;
              puVar16 = &UNK_14000441d;
              if (bVar22) {
                puVar16 = puVar15;
              }
              func_0x000140002192((longlong)&uStack_50 + 3,puVar16,0xe);
            }
            func_0x000140002198(auStack_4c + 6,7,&UNK_140004410,uVar3);
            func_0x000140002240(uVar11,uVar11 + 1,0x14);
            func_0x00014000222e(uVar11,(longlong)&uStack_50 + 3,0x400);
            func_0x00014000222e(uVar19,&uStack_50,0x400);
            func_0x000140002216(uVar19,0x10000000,6,0xffffffffffffffff);
            uVar12 = func_0x0001400021e6(uVar11);
            puVar15 = (undefined *)func_0x000140002204(uVar12);
            uVar2 = func_0x000140002234(uVar19 + 6);
            uStack_190 = (undefined *)0x0;
            puStack_198 = puVar15;
            func_0x00014000223a(uVar19 + 6,0,uVar2,0xffffffffffffffff);
            if (puStack_130 != (undefined *)0x0) {
              lStack_128 = 0;
              func_0x00014000218c();
            }
            iVar21 = iVar21 + 8;
            uVar19 = uVar19 + 8;
          } while (iVar21 < iVar8);
        }
        goto code_r0x000140001dce;
      }
      puVar15 = &UNK_140004390;
    }
    FUN_140002150(puVar15);
  }
  uVar12 = func_0x0001400021aa(0xc);
  lVar10 = func_0x000140002252(param_1);
  uVar19 = uStack_110;
  uVar13 = func_0x000140002258(param_1,0,1);
  lVar10 = (lVar10 - uVar11) + uVar19;
  puStack_198 = (undefined *)CONCAT44(puStack_198._4_4_,1);
  func_0x000140002228(param_1,uStack_138,uVar19,lVar10);
  uStack_190 = (undefined *)((ulonglong)uStack_190 & 0xffffffff00000000);
  puStack_198 = &UNK_140004418;
  func_0x0001400021e0(uVar12,uVar19,lVar10,0);
  func_0x000140002258(param_1,uVar13,0);
code_r0x000140001dce:
  uStack_160 = (ulonglong)(ushort)puStack_178[2];
  puStack_198._0_4_ = 0x41;
  func_0x0001400021ce(*puStack_150,0xffffffffffffffff,&uStack_160,8);
  uStack_160 = (ulonglong)(ushort)puStack_178[1];
  puStack_198._0_4_ = 0x41;
  func_0x0001400021ce(*puStack_150,0xfffffffffffffffe,&uStack_160,8);
  uStack_160 = (ulonglong)*(ushort *)((longlong)puStack_178 + 6);
  puStack_198._0_4_ = 0x41;
  func_0x0001400021ce(*puStack_150,0xfffffffffffffffd,&uStack_160,8);
  uStack_160 = 0;
  puStack_198._0_4_ = 0x41;
  func_0x0001400021ce(*puStack_150,0xfffffffffffffffc,&uStack_160,8);
  uStack_160 = (ulonglong)*puStack_178;
  puStack_198 = (undefined *)CONCAT44(puStack_198._4_4_,0x41);
  func_0x0001400021ce(*puStack_150,0xfffffffffffffffb,&uStack_160,8);
  FUN_1400022f0(uStack_38 ^ (ulonglong)auStack_1b8);
  return;
}

