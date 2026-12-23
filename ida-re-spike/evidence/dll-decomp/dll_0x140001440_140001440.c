// requested: 0x140001440
// resolved: FUN_140001440 @ 140001440


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001440(undefined8 param_1,ushort param_2)

{
  code *pcVar1;
  ushort uVar2;
  char cVar3;
  int iVar4;
  undefined4 uVar5;
  longlong lVar6;
  longlong lVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  undefined8 uVar10;
  char *pcVar11;
  longlong lVar12;
  ulonglong uVar13;
  undefined8 uVar14;
  ulonglong uVar15;
  undefined8 uVar16;
  uint uVar17;
  uint uVar18;
  int iVar19;
  ulonglong uVar20;
  bool bVar21;
  undefined8 uStackX_8;
  char acStack_448 [16];
  char acStack_438 [1024];
  ulonglong uStack_38;
  undefined8 uStack_30;
  
  uStack_30 = &UNK_14000146a;
  uVar2 = param_2;
  lVar6 = FUN_140001c80();
  uRam00000001400052e0 = uVar2;
  lVar6 = -lVar6;
  uStack_38 = _DAT_140005040 ^ (ulonglong)(acStack_438 + lVar6 + 0x410);
  *(undefined8 *)(acStack_448 + lVar6 + 0x470) = param_1;
  bRam00000001400052c0 = (byte)(uRam00000001400052e0 >> 8) & 1;
  uRam00000001400052c8 = 0xffffffffffffffff;
  uVar13 = 0;
  uRam00000001400052d0 = 0xffffffffffffffff;
  acStack_438[lVar6 + 0x430] = '\0';
  acStack_448[lVar6 + 0x450] = '\0';
  uVar8 = 0;
  pcVar11 = acStack_448 + lVar6 + 0x468;
  pcVar11[0] = '\0';
  pcVar11[1] = '\0';
  pcVar11[2] = '\0';
  pcVar11[3] = '\0';
  pcVar11[4] = '\0';
  pcVar11[5] = '\0';
  pcVar11[6] = '\0';
  pcVar11[7] = '\0';
  uVar20 = 0;
  pcVar11 = acStack_448 + lVar6 + 0x460;
  pcVar11[0] = '\0';
  pcVar11[1] = '\0';
  pcVar11[2] = '\0';
  pcVar11[3] = '\0';
  pcVar11[4] = '\0';
  pcVar11[5] = '\0';
  pcVar11[6] = '\0';
  pcVar11[7] = '\0';
  lVar12 = 0;
  acStack_448[0] = '\0';
  iVar19 = 0;
  *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_1400014ec;
  lVar7 = func_0x000140001be7(acStack_438,0x400,param_1);
  if (lVar7 != 0) {
code_r0x000140001500:
    uVar13 = 0;
    *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001517;
    func_0x000140001b8d(acStack_438,0x2d,0x20);
    for (pcVar11 = acStack_438; cVar3 = *pcVar11, -1 < cVar3; pcVar11 = pcVar11 + 1) {
      *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000152f;
      iVar4 = isspace(cVar3);
      if (iVar4 == 0) break;
    }
    uVar15 = uVar13;
    if (*pcVar11 != '\0') {
code_r0x000140001544:
      uVar17 = (uint)uVar15;
      if ((longlong)uVar13 < 0x400) {
        *(char **)(acStack_448 + uVar13 * 8 + lVar6 + 0x480) = pcVar11;
        do {
          cVar3 = *pcVar11;
          if (-1 < cVar3) {
            *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001561;
            iVar4 = isspace(cVar3);
            if (iVar4 != 0) {
              if (*pcVar11 != '\0') {
                *pcVar11 = '\0';
                goto code_r0x000140001577;
              }
              goto code_r0x000140001580;
            }
          }
          if (*pcVar11 == '\0') goto code_r0x000140001580;
          pcVar11 = pcVar11 + 1;
        } while( true );
      }
      goto code_r0x00014000159e;
    }
    goto code_r0x0001400015ee;
  }
code_r0x000140001618:
  uVar14 = 0;
  iVar19 = 0x10;
  if ((uRam00000001400052e0 & 1) == 0) goto code_r0x000140001982;
  if ((uRam00000001400052d8 < 0x10000) && (uVar13 < 5)) {
    *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000163f;
    lVar12 = func_0x000140001bc9();
    *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001652;
    cVar3 = func_0x000140001b9f(3,4);
    if (((cVar3 != '\0') && ((*(uint *)(lVar12 + 8) & 0x10000000) != 0)) ||
       ((*(byte *)(lVar12 + 8) & 4) != 0)) goto code_r0x000140001663;
  }
  else {
code_r0x000140001663:
    uVar14 = 1;
    iVar19 = 0x20;
  }
  if ((uRam00000001400052d8 < 0x100000001) && (*(ulonglong *)(acStack_448 + lVar6 + 0x460) < 9)) {
    if (iVar19 != 0x10) {
      if (iVar19 != 0x20) {
        if (iVar19 != 0x40) {
          if (*under_debugger_exref == (code)0x0) {
            *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_1400019d5;
            func_0x000140001b87(0xadd);
            pcVar1 = (code *)swi(3);
            (*pcVar1)();
            return;
          }
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        goto code_r0x000140001946;
      }
      *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001930;
      func_0x000140001ba5(3,4,0);
      uVar10 = 2;
      goto code_r0x00014000194b;
    }
    uVar10 = 2;
    uVar16 = 0;
  }
  else {
    uVar14 = 2;
code_r0x000140001946:
    uVar10 = 4;
code_r0x00014000194b:
    uVar16 = 1;
  }
  *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001958;
  func_0x000140001ba5(3,uVar10,uVar16);
  *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001964;
  uVar10 = func_0x000140001bb7(uRam00000001400052d0);
  *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000196f;
  func_0x000140001bc3(uVar10,uVar14);
  *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000197b;
  func_0x000140001be1(uRam00000001400052c8);
code_r0x000140001982:
  if ((uRam00000001400052e0 >> 9 & 1) == 0) {
    *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000198e;
    func_0x000140001bdb();
  }
  *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000199d;
  FUN_140001ce0(uStack_38 ^ (ulonglong)(acStack_438 + lVar6 + 0x410));
  return;
code_r0x000140001580:
  cVar3 = *pcVar11;
  if (cVar3 < '\0') goto code_r0x000140001593;
  *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000158f;
  iVar4 = isspace(cVar3);
  if (iVar4 == 0) goto code_r0x000140001593;
code_r0x000140001577:
  pcVar11 = pcVar11 + 1;
  goto code_r0x000140001580;
code_r0x000140001593:
  uVar17 = uVar17 + 1;
  uVar15 = (ulonglong)uVar17;
  uVar13 = uVar13 + 1;
  if (*pcVar11 == '\0') goto code_r0x00014000159e;
  goto code_r0x000140001544;
code_r0x00014000159e:
  if (uVar17 != 0) {
    pcVar11 = *(char **)(acStack_448 + lVar6 + 0x480);
    if ((*pcVar11 != ';') && (*pcVar11 != '#')) {
      iVar19 = iVar19 + 1;
      *(int *)(acStack_448 + lVar6 + 0x454) = iVar19;
      *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_1400015ca;
      iVar4 = func_0x000140002aae(pcVar11,&UNK_140003274);
      if ((iVar4 == 0) && (uVar17 == 1)) {
        acStack_438[lVar6 + 0x430] = '\x01';
        lVar12 = uVar20 - uVar8;
        *(longlong *)(acStack_448 + lVar6 + 0x468) = lVar12;
      }
      else {
        cVar3 = acStack_438[lVar6 + 0x430];
        *(char **)(acStack_448 + lVar6 + 0x448) = pcVar11;
        uVar14 = 8;
        if (cVar3 == '\0') {
          uVar14 = 0x10;
        }
        *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_1400016da;
        uVar8 = _strtoui64(pcVar11,acStack_448 + lVar6 + 0x448,uVar14);
        lVar7 = *(longlong *)(acStack_448 + lVar6 + 0x448);
        *(ulonglong *)(acStack_448 + lVar6 + 0x458) = uVar8;
        uVar15 = lVar7 - (longlong)pcVar11;
        uVar13 = *(ulonglong *)(acStack_448 + lVar6 + 0x460);
        if (*(ulonglong *)(acStack_448 + lVar6 + 0x460) < uVar15) {
          uVar13 = uVar15;
        }
        *(ulonglong *)(acStack_448 + lVar6 + 0x460) = uVar13;
        if (iVar19 == 1) {
          *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001716;
          func_0x000140001b93(acStack_448,lVar7,10);
        }
        if (lVar12 != 0) {
          for (; uVar20 < uVar8; uVar20 = uVar20 + lVar12) {
            *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000172e;
            FUN_140001a50(uVar20,uVar20 + lVar12);
          }
        }
        lVar12 = 0;
        if ((acStack_448[0] == '\0') && (uVar15 < 4)) {
          *(ulonglong *)(acStack_448 + lVar6 + 0x458) = uVar20;
          uVar8 = uVar20;
        }
        else {
          if (((1 < iVar19) && (acStack_438[lVar6 + 0x430] == '\0')) && (uVar20 != uVar8)) {
            *(char **)(acStack_448 + lVar6 + 0x448) = pcVar11;
            *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001779;
            uVar13 = _strtoui64(pcVar11,acStack_448 + lVar6 + 0x448,8);
            if (uVar13 == uVar20) {
              acStack_438[lVar6 + 0x430] = '\x01';
              *(char **)(acStack_448 + lVar6 + 0x448) = pcVar11;
              *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000179c;
              uVar8 = _strtoui64(pcVar11,acStack_448 + lVar6 + 0x448,8);
              *(ulonglong *)(acStack_448 + lVar6 + 0x458) = uVar8;
            }
          }
          lVar12 = 1;
        }
        uVar13 = 0;
        if (lVar12 < (int)uVar17) {
          uVar18 = *(uint *)(acStack_448 + lVar6 + 0x450);
          do {
            pcVar11 = *(char **)(acStack_448 + lVar12 * 8 + lVar6 + 0x480);
            *(char **)(acStack_448 + lVar6 + 0x448) = pcVar11;
            if (*(int *)(acStack_448 + lVar6 + 0x454) == 1) {
              if ((char)uVar18 != '\0') goto code_r0x000140001820;
              *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_1400017e3;
              lVar7 = func_0x000140002ab4(pcVar11);
              if (lVar7 == 6) {
                *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_1400017fd;
                _strtoui64(pcVar11,acStack_448 + lVar6 + 0x448,8);
                lVar7 = *(longlong *)(acStack_448 + lVar6 + 0x448);
                uVar18 = uVar18 & 0xff;
                *(char **)(acStack_448 + lVar6 + 0x448) = pcVar11;
                if (lVar7 - (longlong)pcVar11 == 6) {
                  uVar18 = 1;
                }
                goto code_r0x00014000181b;
              }
code_r0x000140001828:
              uVar14 = 0x10;
            }
            else {
code_r0x00014000181b:
              if ((char)uVar18 == '\0') goto code_r0x000140001828;
code_r0x000140001820:
              uVar14 = 8;
            }
            *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000183c;
            uVar5 = _strtoui64(pcVar11,acStack_448 + lVar6 + 0x448,uVar14);
            lVar7 = *(longlong *)(acStack_448 + lVar6 + 0x448);
            if (lVar7 - (longlong)pcVar11 < 2) {
              if (pcVar11[1] != '\0') break;
              cVar3 = *pcVar11;
              *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001862;
              lVar7 = func_0x000140002a90(&UNK_14000329c,(int)cVar3);
              if (lVar7 == 0) break;
            }
            else {
              *(undefined4 *)(uVar13 + 0x1400050c0) = uVar5;
              uVar13 = uVar13 + (lVar7 - (longlong)pcVar11) /
                                (longlong)((ulonglong)((char)uVar18 != '\0') + 2);
            }
            lVar12 = lVar12 + 1;
          } while (lVar12 < (int)uVar17);
          uVar8 = *(ulonglong *)(acStack_448 + lVar6 + 0x458);
          *(uint *)(acStack_448 + lVar6 + 0x450) = uVar18;
        }
        *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_1400018a6;
        lVar12 = func_0x000140001bcf();
        uVar15 = 0x100000000;
        if (*(int *)(lVar12 + 0x18) == 8) {
          uVar15 = 0xffffffffffffffff;
        }
        if ((longlong)uVar13 < 0) {
          bVar21 = -uVar13 < uVar8;
          uVar9 = -uVar8;
        }
        else {
          uVar9 = ~uVar8;
          bVar21 = uVar13 < uVar9;
        }
        if (((!bVar21 && uVar13 != uVar9) || (uVar15 < uVar13 + uVar8)) ||
           (uVar20 = uVar13 + uVar8, !bVar21 && uVar13 != uVar9)) {
          *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001901;
          FUN_140001b50(&UNK_1400032b0,uVar13,uVar15 - uVar8);
          uVar20 = uVar15;
        }
        *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_14000190f;
        FUN_140001a50(uVar8,uVar20);
        lVar12 = *(longlong *)(acStack_448 + lVar6 + 0x468);
        iVar19 = *(int *)(acStack_448 + lVar6 + 0x454);
      }
    }
  }
code_r0x0001400015ee:
  uVar14 = *(undefined8 *)(acStack_448 + lVar6 + 0x470);
  *(undefined **)((longlong)&uStack_30 + lVar6) = &UNK_140001604;
  lVar7 = func_0x000140001be7(acStack_438,0x400,uVar14);
  if (lVar7 == 0) goto code_r0x00014000160d;
  goto code_r0x000140001500;
code_r0x00014000160d:
  uVar13 = *(ulonglong *)(acStack_448 + lVar6 + 0x460);
  goto code_r0x000140001618;
}

