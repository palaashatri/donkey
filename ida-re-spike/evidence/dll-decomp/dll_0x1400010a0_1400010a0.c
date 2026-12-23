// requested: 0x1400010a0
// resolved: FUN_1400010a0 @ 1400010a0


/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1400010a0(undefined8 param_1,ushort param_2)

{
  undefined8 *puVar1;
  longlong *plVar2;
  code *pcVar3;
  undefined1 auVar4 [16];
  bool bVar5;
  longlong *plVar6;
  char cVar7;
  int iVar8;
  longlong lVar9;
  longlong *plVar10;
  longlong *plVar11;
  undefined8 *puVar12;
  undefined8 *puVar13;
  ulonglong uVar14;
  char *pcVar15;
  undefined1 *puVar16;
  longlong **pplVar17;
  undefined8 uVar18;
  undefined *puVar19;
  uint uVar20;
  ulonglong uVar21;
  longlong lVar22;
  undefined8 *puVar23;
  ulonglong uVar24;
  byte bVar25;
  byte bVar26;
  ushort uVar27;
  undefined1 auStack_738 [32];
  longlong **pplStack_718;
  int *piStack_710;
  undefined8 uStack_708;
  ushort auStack_6f8 [4];
  longlong *plStack_6f0;
  longlong *plStack_6e8;
  ushort uStack_6e0;
  int iStack_6dc;
  longlong **pplStack_6d8;
  longlong lStack_6d0;
  undefined8 uStack_6c8;
  ulonglong uStack_6c0;
  uint uStack_6b8;
  undefined8 *puStack_6b0;
  longlong lStack_6a8;
  undefined8 uStack_6a0;
  undefined1 auStack_698 [8];
  longlong lStack_690;
  longlong lStack_688;
  undefined8 uStack_680;
  undefined8 *puStack_678;
  longlong lStack_670;
  undefined8 uStack_668;
  char acStack_658 [272];
  undefined1 auStack_548 [272];
  longlong *aplStack_438 [3];
  undefined2 uStack_420;
  undefined2 uStack_3dc;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_14000e080 ^ (ulonglong)auStack_738;
  uStack_6e0 = param_2;
  func_0x000140008054(&UNK_14000a858,1);
  iVar8 = FUN_140005280(param_1);
  if (iVar8 == 0) {
    if (*under_debugger_exref == (code)0x0) {
      func_0x000140007fb2(0x4e2f);
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
    pcVar3 = (code *)swi(3);
    (*pcVar3)();
    return;
  }
  uVar27 = (byte)~(byte)(param_2 >> 0xb) & 0xff01;
  bVar25 = 0;
  uStack_6b8 = uStack_6b8 & 0xffffff00;
  bVar26 = 1;
  acStack_658[0] = '\0';
  auStack_6f8[0] = uVar27;
  lVar9 = FUN_140005a10(0xbbe,acStack_658,0x104);
  if (lVar9 != 1) {
    cVar7 = '\0';
    pplStack_718 = &plStack_6f0;
    iVar8 = RegOpenKeyExA(0xffffffff80000002,&UNK_14000a6c8,0,0x20019);
    if (iVar8 == 0) {
      uVar20 = 0;
      puVar23 = (undefined8 *)0x14000e030;
      do {
        iStack_6dc = 0x104;
        piStack_710 = &iStack_6dc;
        pplStack_718 = aplStack_438;
        iVar8 = RegQueryValueExA(plStack_6f0,*puVar23,0,auStack_698);
        if (iVar8 == 0) {
          uStack_708 = 0;
          piStack_710 = (int *)&UNK_14000a650;
          pplStack_718 = (longlong **)&UNK_14000a724;
          func_0x000140007fd0(acStack_658,0x104,aplStack_438,&UNK_14000a728);
          cVar7 = func_0x000140007fee(acStack_658);
          if (cVar7 != '\0') break;
        }
        uVar20 = uVar20 + 1;
        puVar23 = puVar23 + 1;
      } while (uVar20 < 3);
      RegCloseKey(plStack_6f0);
      uVar27 = auStack_6f8[0];
      param_2 = uStack_6e0;
      if (cVar7 == '\0') goto code_r0x00014000123a;
    }
    else {
code_r0x00014000123a:
      cVar7 = func_0x000140007fe8(acStack_658,0x104,&UNK_14000a660,0);
      if (cVar7 == '\0') {
        cVar7 = func_0x000140008000(acStack_658,0x104,0x26);
        if (cVar7 == '\0') {
          acStack_658[0] = '\0';
        }
        else {
          func_0x000140007fbe(aplStack_438,acStack_658,0x104);
          uVar21 = 0;
          do {
            piStack_710 = (int *)0x0;
            pplStack_718 = (longlong **)&UNK_14000a650;
            func_0x000140007fd0(acStack_658,0x104,aplStack_438,
                                *(undefined8 *)(&UNK_14000a670 + uVar21));
            cVar7 = func_0x000140007fee(acStack_658);
            if (cVar7 != '\0') goto code_r0x0001400012e4;
            uVar21 = uVar21 + 8;
          } while (uVar21 < 0x10);
          acStack_658[0] = '\0';
        }
        goto code_r0x0001400012f7;
      }
    }
code_r0x0001400012e4:
    lVar9 = func_0x0001400090ce(acStack_658);
    *(undefined1 *)((longlong)acStack_658 + lVar9 + -10) = 0;
  }
code_r0x0001400012f7:
  lRam000000014000e1a0 = 0;
  if ((param_2 & 8) != 0) {
    auStack_6f8[0] = 0;
    pplStack_718 = (longlong **)acStack_658;
    iVar8 = FUN_140004bd0(&UNK_14000a8a0,FUN_1400051c0,auStack_6f8,0x14000e1a0);
    if (iVar8 == 0) {
      FUN_140004b30(0);
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
    bVar26 = (byte)auStack_6f8[0] & 1;
    bVar25 = (byte)(auStack_6f8[0] >> 1) & 1;
    uStack_6b8 = CONCAT11((byte)(auStack_6f8[0] >> 10),(char)(auStack_6f8[0] >> 2)) & 0xffffff01;
    lRam000000014000e1a0 = lRam000000014000e1a0 << 0x14;
    if (lRam000000014000e1a0 < 0) {
      lRam000000014000e1a0 = 0;
    }
  }
  func_0x00014000801e(0xf,0xffffffffffffffff);
  func_0x00014000801e(0x10,0xffffffffffffffff);
  func_0x00014000801e(0xe,0);
  func_0x00014000801e(5,0xb);
  func_0x00014000801e(0xc,0);
  if (bVar26 != 0) {
    cRam000000014000e1a8 = '\x01';
    FUN_140005b70(&UNK_14000aa80);
    FUN_140005b10(3);
    func_0x000140008042(aplStack_438,0x400);
    cVar7 = (**(code **)callui_exref)(0x430,&UNK_14000aaa4,1);
    if ((cVar7 == '\0') || (iVar8 = (**(code **)callui_exref)(0x3ed,aplStack_438,0,0), iVar8 == 0))
    {
      bVar5 = false;
    }
    else {
      bVar5 = true;
    }
    if (cRam000000014000e1a8 != '\0') {
      (**(code **)callui_exref)(0x18,10,0);
      cRam000000014000e1a8 = '\0';
    }
    if (bVar5) goto code_r0x000140001d9f;
    FUN_140005dc0(&UNK_14000aab0);
  }
  FUN_140005b10(0);
  plStack_6f0 = (longlong *)FUN_140008084(0x198);
  if (plStack_6f0 == (longlong *)0x0) {
    plVar10 = (longlong *)0x0;
  }
  else {
    plVar10 = (longlong *)FUN_140005e80(plStack_6f0);
  }
  if (acStack_658[0] != '\0') {
    func_0x000140007aa0(plVar10,acStack_658);
    FUN_1400059d0(&UNK_14000aaf8,acStack_658);
  }
  cVar7 = FUN_140007500(plVar10);
  if (cVar7 == '\0') {
    FUN_140004b30(&UNK_14000ab20);
    pcVar3 = (code *)swi(3);
    (*pcVar3)();
    return;
  }
  lVar9 = func_0x000140008018(0x61,auStack_548,0x104);
  if (0 < lVar9) {
    func_0x000140007fd6(aplStack_438,0x104,auStack_548);
    (**(code **)(*(longlong *)plVar10[0x2c] + 0x150))((longlong *)plVar10[0x2c],aplStack_438);
  }
  lVar9 = func_0x000140008018(0x61,auStack_548,0x104);
  if ((0 < lVar9) && (cVar7 = FUN_1400076f0(plVar10,auStack_548), cVar7 != '\0')) {
    cRam000000014000e1a8 = '\x01';
    FUN_140005b70(&UNK_14000ab80);
    (**(code **)(*(longlong *)plVar10[0x29] + 0x1b0))((longlong *)plVar10[0x29],0x20000);
    cVar7 = FUN_140007f80(plVar10);
    if (cVar7 == '\0') {
      FUN_140004b30(&UNK_14000aba0);
code_r0x000140001e52:
      func_0x00014000807e(&UNK_14000acb8);
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
    FUN_1400076c0(plVar10);
    plVar11 = (longlong *)plVar10[0x29];
    iVar8 = (**(code **)(*plVar11 + 0x150))(plVar11);
    uVar18 = 4;
    if (iVar8 != 0) {
      func_0x000140008024(3,4,0);
      uVar18 = 2;
    }
    func_0x000140008024(3,uVar18,1);
    plStack_6f0 = (longlong *)0xffffffffffffffff;
    cVar7 = func_0x000140008030(&plStack_6f0,&UNK_14000a558,0,1);
    if (cVar7 != '\0') {
      func_0x0001400090bc(aplStack_438,0,0xf8);
      uStack_420 = 0x10b;
      if (iVar8 == 0) {
        uStack_420 = 0x20b;
      }
      iVar8 = (**(code **)(*plVar11 + 0x110))(plVar11,&iStack_6dc,auStack_698);
      if ((iVar8 == 0) && (iStack_6dc == 1)) {
        uStack_3dc = 1;
      }
      else {
        uStack_3dc = 2;
      }
      func_0x000140008036(plStack_6f0,aplStack_438,0xf8);
    }
    lStack_690 = 0;
    lStack_688 = 0;
    uStack_680 = 0;
    plStack_6f0 = (longlong *)&UNK_14000a860;
    plStack_6e8 = &lStack_690;
    iVar8 = FUN_140007cf0(plVar10,&plStack_6f0);
    lVar9 = lStack_688 * 0x50 + lStack_690;
    FUN_140004140(lStack_690,lVar9,(lVar9 - lStack_690) / 0x50,0);
    if (cRam000000014000e1a8 != '\0') {
      (**(code **)callui_exref)(0x18,10,0);
      cRam000000014000e1a8 = '\0';
    }
    if (iVar8 < 1) {
      cRam000000014000e1a8 = '\x01';
      FUN_140005b70(&UNK_14000abe8);
      puStack_678 = (undefined8 *)0x0;
      lStack_670 = 0;
      uStack_668 = 0;
      FUN_1400071d0(plVar10,&puStack_678,&lStack_690);
      lVar22 = lStack_688 * 0x50 + lStack_690;
      plStack_6f0 = (longlong *)0x0;
      plStack_6e8 = (longlong *)0x0;
      plVar11 = (longlong *)FUN_140008084(0x18);
      *plVar11 = (longlong)plVar11;
      plVar11[1] = (longlong)plVar11;
      for (lVar9 = lStack_690; plStack_6f0 = plVar11, lVar9 != lVar22; lVar9 = lVar9 + 0x50) {
        if (plStack_6e8 == (longlong *)0xaaaaaaaaaaaaaaa) goto code_r0x000140001e52;
        pplStack_6d8 = &plStack_6f0;
        lStack_6d0 = 0;
        puVar12 = (undefined8 *)FUN_140008084(0x18);
        puVar12[2] = lVar9;
        plStack_6e8 = (longlong *)((longlong)plStack_6e8 + 1);
        puVar23 = (undefined8 *)plVar11[1];
        *puVar12 = plVar11;
        puVar12[1] = puVar23;
        lStack_6d0 = 0;
        plVar11[1] = (longlong)puVar12;
        *puVar23 = puVar12;
        plVar11 = plStack_6f0;
      }
      if (bVar25 == 0) {
        puVar12 = puStack_678 + lStack_670 * 10;
        for (puVar23 = puStack_678; puVar23 != puVar12; puVar23 = puVar23 + 10) {
          lVar9 = func_0x000140006600(plVar10,&lStack_690,*puVar23);
          plVar11 = plStack_6f0;
          if (lVar9 == 0) {
            if (plStack_6e8 == (longlong *)0xaaaaaaaaaaaaaaa) goto code_r0x000140001e52;
            pplStack_6d8 = &plStack_6f0;
            lStack_6d0 = 0;
            puVar13 = (undefined8 *)FUN_140008084(0x18);
            puVar13[2] = puVar23;
            plStack_6e8 = (longlong *)((longlong)plStack_6e8 + 1);
            puVar1 = (undefined8 *)plVar11[1];
            *puVar13 = plVar11;
            puVar13[1] = puVar1;
            lStack_6d0 = 0;
            plVar11[1] = (longlong)puVar13;
            *puVar1 = puVar13;
          }
        }
      }
      FUN_140003e90(plStack_6f0,plStack_6e8,0);
      plVar11 = (longlong *)*plStack_6f0;
      if (plVar11 != plStack_6f0) {
        do {
          FUN_1400056a0(plVar10,plVar11[2],uVar27 & 0xff);
          (**(code **)callui_exref)(0x1b);
          plVar11 = (longlong *)*plVar11;
        } while (plVar11 != plStack_6f0);
      }
      if (cRam000000014000e1a8 != '\0') {
        (**(code **)callui_exref)(0x18,10,0);
        cRam000000014000e1a8 = '\0';
      }
      puStack_6b0 = (undefined8 *)0x0;
      lStack_6a8 = 0;
      uStack_6a0 = 0;
      lVar9 = func_0x000140008012(0x13);
      if ((lVar9 != -1) && (cVar7 = FUN_140006630(plVar10,&puStack_6b0), cVar7 != '\0')) {
        cRam000000014000e1a8 = '\x01';
        FUN_140005b70(&UNK_14000ac08);
        puVar23 = puStack_6b0;
        if (puStack_6b0 != puStack_6b0 + lStack_6a8 * 3) {
          do {
            puVar19 = &UNK_14000acb0;
            if (puVar23[1] != 0) {
              puVar19 = (undefined *)*puVar23;
            }
            FUN_140004b80(&UNK_14000a790,puVar19);
            puVar23 = puVar23 + 3;
          } while (puVar23 != puStack_6b0 + lStack_6a8 * 3);
        }
        if (cRam000000014000e1a8 != '\0') {
          (**(code **)callui_exref)(0x18,10,0);
          cRam000000014000e1a8 = '\0';
        }
      }
      plVar11 = *(longlong **)plVar10[0x2e];
      if (plVar11 != (longlong *)plVar10[0x2e]) {
        do {
          func_0x000140007fca(auStack_548,0x104,&UNK_14000ac28,plVar11[4]);
          uVar21 = plVar11[5];
          if (uVar21 <= *(ulonglong *)(*plVar10 + 0x10)) {
            pplStack_718 = (longlong **)((ulonglong)pplStack_718 & 0xffffffff00000000);
            func_0x00014000806c(uVar21,uVar21,auStack_548,1);
          }
          plVar2 = (longlong *)plVar11[2];
          if (*(char *)((longlong)plVar2 + 0x19) == '\0') {
            cVar7 = *(char *)(*plVar2 + 0x19);
            plVar11 = plVar2;
            plVar2 = (longlong *)*plVar2;
            while (cVar7 == '\0') {
              cVar7 = *(char *)(*plVar2 + 0x19);
              plVar11 = plVar2;
              plVar2 = (longlong *)*plVar2;
            }
          }
          else {
            cVar7 = *(char *)(plVar11[1] + 0x19);
            plVar6 = (longlong *)plVar11[1];
            plVar2 = plVar11;
            while ((plVar11 = plVar6, cVar7 == '\0' && (plVar2 == (longlong *)plVar11[2]))) {
              cVar7 = *(char *)(plVar11[1] + 0x19);
              plVar6 = (longlong *)plVar11[1];
              plVar2 = plVar11;
            }
          }
        } while (plVar11 != (longlong *)plVar10[0x2e]);
      }
      if (((char)uStack_6b8 == '\0') &&
         (cVar7 = FUN_1400065d0(plVar10,&UNK_14000ac34), cVar7 != '\0')) {
        cRam000000014000e1a8 = '\x01';
        FUN_140005b70(&UNK_14000ac38);
        uVar21 = 1;
        pplStack_6d8 = (longlong **)0x0;
        lStack_6d0 = 0;
        uStack_6c8 = 0;
        uVar24 = 0xffffffffffffffff;
        cVar7 = FUN_1400064f0(plVar10,&pplStack_6d8);
        while (cVar7 != '\0') {
          if (uStack_6c0 <= *(ulonglong *)(*plVar10 + 0x10)) {
            if (uVar24 == 0xffffffffffffffff) {
code_r0x000140001b4c:
              pplVar17 = (longlong **)&UNK_14000acb0;
              if (lStack_6d0 != 0) {
                pplVar17 = pplStack_6d8;
              }
              lVar9 = func_0x00014000908c(pplVar17,0x21);
              uVar14 = 0xffffffffffffffff;
              if (lVar9 != 0) {
                uVar14 = lVar9 - (longlong)pplVar17;
              }
              if (uVar14 != 0xffffffffffffffff) goto code_r0x000140001b8b;
            }
            else {
              uVar14 = lStack_6d0 - 1;
              if (lStack_6d0 == 0) {
                uVar14 = 0;
              }
              if (uVar14 < uVar24) goto code_r0x000140001b4c;
              if ((lStack_6d0 != 0) || (pcVar15 = (char *)0x14000e1a9, uVar24 != 0)) {
                pcVar15 = (char *)(uVar24 + (longlong)pplStack_6d8);
              }
              uVar14 = uVar24;
              if (*pcVar15 != '!') goto code_r0x000140001b4c;
code_r0x000140001b8b:
              if ((lStack_6d0 != 0) || (puVar16 = (undefined1 *)0x14000e1a9, uVar14 != 0)) {
                puVar16 = (undefined1 *)(uVar14 + (longlong)pplStack_6d8);
              }
              *puVar16 = 0;
              pplVar17 = (longlong **)0x14000e1a9;
              if (lStack_6d0 != 0) {
                pplVar17 = pplStack_6d8;
              }
              func_0x000140007fc4(pplVar17);
              if ((lStack_6d0 == 0) && (uVar14 == 0)) {
                puVar19 = (undefined *)0x14000e1a9;
              }
              else {
                puVar19 = (undefined *)((longlong)pplStack_6d8 + uVar14);
              }
              *puVar19 = 0x5f;
              uVar24 = uVar14;
            }
            pplVar17 = (longlong **)&UNK_14000acb0;
            if (lStack_6d0 != 0) {
              pplVar17 = pplStack_6d8;
            }
            func_0x000140008066(uStack_6c0,pplVar17,0x1c00);
            if (uVar21 == (uVar21 / 10000) * 10000) {
              FUN_140005a40(&UNK_14000ac50,uVar21);
            }
            uVar21 = uVar21 + 1;
            auVar4._8_8_ = 0;
            auVar4._0_8_ = uVar21;
            lVar9 = SUB168(ZEXT816(0x47ae147ae147ae15) * auVar4,8);
            if ((uVar21 == ((uVar21 - lVar9 >> 1) + lVar9 >> 6) * 100) &&
               (cVar7 = (**(code **)callui_exref)(0x1b), cVar7 != '\0')) break;
          }
          cVar7 = FUN_1400064f0(plVar10,&pplStack_6d8);
        }
        func_0x0001400065b0(plVar10);
        if (cRam000000014000e1a8 != '\0') {
          (**(code **)callui_exref)(0x18,10,0);
          cRam000000014000e1a8 = '\0';
        }
        if (pplStack_6d8 != (longlong **)0x0) {
          lStack_6d0 = 0;
          func_0x000140007fb8();
        }
      }
      if (puStack_6b0 != (undefined8 *)0x0) {
        if (lStack_6a8 != 0) {
          lVar22 = 0;
          lVar9 = lStack_6a8;
          do {
            plVar11 = (longlong *)((longlong)puStack_6b0 + lVar22);
            if (*plVar11 != 0) {
              plVar11[1] = 0;
              func_0x000140007fb8();
              *plVar11 = 0;
              plVar11[2] = 0;
            }
            lVar22 = lVar22 + 0x18;
            lVar9 = lVar9 + -1;
          } while (lVar9 != 0);
        }
        lStack_6a8 = 0;
        func_0x000140007fb8(puStack_6b0);
        puStack_6b0 = (undefined8 *)0x0;
        uStack_6a0 = 0;
      }
      *(undefined8 *)plStack_6f0[1] = 0;
      puVar23 = (undefined8 *)*plStack_6f0;
      while (puVar23 != (undefined8 *)0x0) {
        puVar12 = (undefined8 *)*puVar23;
        func_0x0001400080c0(puVar23,0x18);
        puVar23 = puVar12;
      }
      func_0x0001400080c0(plStack_6f0,0x18);
      FUN_140004830(&puStack_678);
      FUN_140005fe0(plVar10);
      func_0x0001400080c0(plVar10,0x198);
      cVar7 = (**(code **)callui_exref)(0x430,&UNK_14000aaa4,1);
      if (cVar7 == '\0') {
        FUN_140005dc0(&UNK_14000ac78);
      }
      FUN_140004830(&lStack_690);
code_r0x000140001d9f:
      FUN_140008240(uStack_38 ^ (ulonglong)auStack_738);
      return;
    }
    FUN_140005fe0(plVar10);
    func_0x0001400080c0(plVar10,0x198);
    FUN_140004b30(0);
  }
  func_0x000140007fca(aplStack_438,0x400,&UNK_14000ab48,auStack_548);
  FUN_140004b30(aplStack_438);
  pcVar3 = (code *)swi(3);
  (*pcVar3)();
  return;
}

