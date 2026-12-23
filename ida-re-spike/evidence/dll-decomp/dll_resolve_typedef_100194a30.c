// requested: resolve_typedef
// resolved: resolve_typedef @ 100194a30


byte * resolve_typedef(longlong param_1,byte *param_2)

{
  byte bVar1;
  code *pcVar2;
  undefined8 uVar3;
  int iVar4;
  longlong lVar5;
  char *pcVar6;
  longlong lVar7;
  undefined8 *puVar8;
  byte *pbVar9;
  undefined *puVar10;
  char *pcVar11;
  longlong lVar12;
  undefined8 *puVar13;
  ulonglong uVar14;
  ulonglong uVar15;
  ulonglong uVar16;
  longlong *plVar17;
  byte *pbStackX_10;
  undefined8 uStackX_18;
  undefined8 *puStackX_20;
  char acStack_b8 [8];
  char *pcStack_b0;
  ulonglong uStack_a8;
  ulonglong uStack_a0;
  undefined8 *puStack_98;
  ulonglong uStack_90;
  ulonglong uStack_88;
  longlong lStack_80;
  ulonglong uStack_78;
  ulonglong uStack_70;
  undefined4 auStack_68 [2];
  byte *pbStack_60;
  byte *apbStack_58 [3];
  
                    /* 0x194a30  1573  resolve_typedef */
  if (param_1 == 0) {
    param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
  }
  puStackX_20 = (undefined8 *)0x0;
  uStackX_18 = 0;
  pcStack_b0 = (char *)0x0;
  uStack_a8 = 0;
  uStack_a0 = 0;
  pbStackX_10 = param_2;
  if (param_2 != (byte *)0x0) {
    puStack_98 = (undefined8 *)0x0;
    uStack_90 = 0;
    uStack_88 = 0;
    while( true ) {
      uVar3 = uStackX_18;
      lVar7 = 0;
      bVar1 = *pbStackX_10;
      apbStack_58[0] = pbStackX_10 + 1;
      if (((bVar1 & 0xf) != 0xd) ||
         ((acStack_b8[0] = '\0', (bVar1 & 0x3f) != 0x3d &&
          ((iVar4 = func_0x00010025f620(apbStack_58,acStack_b8), iVar4 != 0 ||
           (acStack_b8[0] != '\0')))))) break;
      pbStack_60 = apbStack_58[0];
      if ((apbStack_58[0] != (byte *)0x0) && (*apbStack_58[0] != 0)) {
        iVar4 = func_0x00010025f810(&pbStack_60);
        pbVar9 = pbStack_60;
        if (-1 < iVar4) {
          lVar12 = (longlong)iVar4;
          lVar5 = func_0x0001015f0dea(pbStack_60,0,lVar12);
          if (lVar5 == 0) {
            pbStack_60 = pbVar9 + lVar12;
            lStack_80 = 0;
            uStack_78 = 0;
            uStack_70 = 0;
            if (lVar12 != 0) {
              lVar5 = lVar12 + 1;
              if (lVar5 != 0) {
                lStack_80 = qvector_reserve(&lStack_80,0,lVar5,1);
              }
              uStack_78 = lVar5;
              func_0x0001015f0dc6(lStack_80,pbVar9,lVar12);
              *(undefined1 *)(lStack_80 + lVar12) = 0;
            }
            FUN_10004c400(&pcStack_b0,&lStack_80);
            if (lStack_80 != 0) {
              uStack_78 = 0;
              qfree();
              lStack_80 = 0;
              uStack_70 = 0;
            }
            pbVar9 = pbStack_60;
            goto code_r0x00010018b228;
          }
        }
        pbStackX_10 = (byte *)0x0;
        break;
      }
      pbVar9 = apbStack_58[0];
      if (pcStack_b0 != (char *)0x0) {
        uStack_a8 = 0;
        qfree(pcStack_b0);
        pcStack_b0 = (char *)0x0;
        uStack_a0 = 0;
        pbVar9 = apbStack_58[0];
      }
code_r0x00010018b228:
      auStack_68[0] = 0;
      pcVar6 = "";
      if (uStack_a8 != 0) {
        pcVar6 = pcStack_b0;
      }
      pbStackX_10 = pbVar9;
      iVar4 = get_named_type(param_1,pcVar6,1,&pbStackX_10,uVar3,0,0,0,auStack_68);
      if (iVar4 == 0) {
        if (puStack_98 != (undefined8 *)0x0) {
          puVar8 = puStack_98;
          if (uStack_90 != 0) {
            uVar14 = uStack_90;
            do {
              if (*(longlong *)(lVar7 + (longlong)puVar8) != 0) {
                *(undefined8 *)(lVar7 + 8 + (longlong)puVar8) = 0;
                qfree();
                *(undefined8 *)(lVar7 + (longlong)puVar8) = 0;
                *(undefined8 *)(lVar7 + 0x10 + (longlong)puVar8) = 0;
                puVar8 = puStack_98;
              }
              lVar7 = lVar7 + 0x18;
              uVar14 = uVar14 - 1;
            } while (uVar14 != 0);
          }
          uStack_90 = 0;
          qfree(puVar8);
          puStack_98 = (undefined8 *)0x0;
          uStack_88 = 0;
        }
        goto code_r0x00010018b613;
      }
      pcVar6 = (char *)0x101fdda60;
      if (uStack_a8 != 0) {
        pcVar6 = pcStack_b0;
      }
      if (*pcVar6 == '#') {
        lVar7 = get_numbered_type_name(param_1,auStack_68[0]);
        if (lVar7 == 0) {
          if (under_debugger == '\0') {
            interr(0xbb);
            pcVar2 = (code *)swi(3);
            pbVar9 = (byte *)(*pcVar2)();
            return pbVar9;
          }
          pcVar2 = (code *)swi(3);
          pbVar9 = (byte *)(*pcVar2)();
          return pbVar9;
        }
        lVar5 = func_0x0001015f0e20(lVar7);
        if (lVar5 == 0) {
          uStack_a8 = 0;
        }
        else {
          uVar14 = lVar5 + 1;
          if (uStack_a0 < uVar14) {
            pcStack_b0 = (char *)qvector_reserve(&pcStack_b0,pcStack_b0,uVar14);
          }
          uStack_a8 = uVar14;
          func_0x0001015f0dc6(pcStack_b0,lVar7,lVar5);
          pcStack_b0[lVar5] = '\0';
        }
      }
      uVar15 = uStack_90;
      puVar8 = puStack_98;
      uVar14 = uStack_a8;
      pcVar6 = pcStack_b0;
      uVar16 = 0;
      if (uStack_90 != 0) {
        puVar13 = puStack_98;
code_r0x00010018b321:
        pcVar11 = "";
        if (uVar14 != 0) {
          pcVar11 = pcVar6;
        }
        puVar10 = &UNK_10198c24b;
        if (puVar13[1] != 0) {
          puVar10 = (undefined *)*puVar13;
        }
        iVar4 = func_0x0001015f0e32(puVar10,pcVar11);
        if (iVar4 != 0) goto code_r0x00010018b34c;
        if (puVar8 != (undefined8 *)0x0) {
          lVar7 = 0;
          do {
            if (*(longlong *)(lVar7 + (longlong)puVar8) != 0) {
              *(undefined8 *)(lVar7 + 8 + (longlong)puVar8) = 0;
              qfree();
              *(undefined8 *)(lVar7 + (longlong)puVar8) = 0;
              *(undefined8 *)(lVar7 + 0x10 + (longlong)puVar8) = 0;
              puVar8 = puStack_98;
            }
            lVar7 = lVar7 + 0x18;
            uVar15 = uVar15 - 1;
          } while (uVar15 != 0);
          uStack_90 = 0;
          qfree(puVar8);
          puStack_98 = (undefined8 *)0x0;
          uStack_88 = 0;
          pcVar6 = pcStack_b0;
        }
        if (pcVar6 == (char *)0x0) {
          return (byte *)0x0;
        }
        goto code_r0x00010018b620;
      }
code_r0x00010018b358:
      lStack_80 = 0;
      uStack_78 = 0;
      uStack_70 = 0;
      if (uVar14 == 0) {
        lVar7 = 0;
      }
      else {
        lVar7 = qalloc_or_throw(uVar14);
        lStack_80 = lVar7;
        uStack_70 = uVar14;
        func_0x0001015f0de4(lVar7,pcStack_b0,uVar14);
        uVar15 = uStack_90;
        puVar8 = puStack_98;
        uStack_78 = uVar14;
      }
      uVar14 = uStack_78;
      if (uStack_88 < uVar15 + 1) {
        puVar8 = (undefined8 *)qvector_reserve(&puStack_98,puVar8);
        uVar15 = uStack_90;
        puStack_98 = puVar8;
      }
      puVar8[uVar15 * 3] = lVar7;
      lStack_80 = 0;
      puVar8[uVar15 * 3 + 1] = uVar14;
      uStack_78 = 0;
      puVar8[uVar15 * 3 + 2] = uVar14;
      uStack_70 = 0;
      uVar14 = uStack_90 + 1;
      uStack_90 = uVar14;
      if (((bVar1 & 0x30) != 0x30) &&
         (((*pbStackX_10 & 0xf) != 0xd || ((*pbStackX_10 & 0x30) != (bVar1 & 0x30))))) {
        if (puStack_98 != (undefined8 *)0x0) {
          puVar8 = puStack_98;
          if (uVar14 != 0) {
            lVar7 = 0;
            do {
              if (*(longlong *)(lVar7 + (longlong)puVar8) != 0) {
                *(undefined8 *)(lVar7 + 8 + (longlong)puVar8) = 0;
                qfree();
                *(undefined8 *)(lVar7 + (longlong)puVar8) = 0;
                *(undefined8 *)(lVar7 + 0x10 + (longlong)puVar8) = 0;
                puVar8 = puStack_98;
              }
              lVar7 = lVar7 + 0x18;
              uVar14 = uVar14 - 1;
            } while (uVar14 != 0);
          }
          uStack_90 = 0;
          qfree(puVar8);
          puStack_98 = (undefined8 *)0x0;
          uStack_88 = 0;
        }
code_r0x00010018b613:
        pcVar6 = pcStack_b0;
        if (pcStack_b0 != (char *)0x0) {
code_r0x00010018b620:
          uStack_a8 = 0;
          qfree(pcVar6);
        }
        return (byte *)0x0;
      }
    }
    if (puStack_98 != (undefined8 *)0x0) {
      if (uStack_90 != 0) {
        uVar14 = uStack_90;
        do {
          plVar17 = (longlong *)((longlong)puStack_98 + lVar7);
          if (*plVar17 != 0) {
            plVar17[1] = 0;
            qfree();
            *plVar17 = 0;
            plVar17[2] = 0;
          }
          lVar7 = lVar7 + 0x18;
          uVar14 = uVar14 - 1;
        } while (uVar14 != 0);
      }
      uStack_90 = 0;
      qfree(puStack_98);
    }
  }
  pbVar9 = pbStackX_10;
  if (puStackX_20 != (undefined8 *)0x0) {
    pcVar6 = (char *)*puStackX_20;
    uVar14 = puStackX_20[2];
    *puStackX_20 = pcStack_b0;
    puStackX_20[1] = uStack_a8;
    puStackX_20[2] = uStack_a0;
    pcStack_b0 = pcVar6;
    uStack_a0 = uVar14;
  }
  if (pcStack_b0 != (char *)0x0) {
    uStack_a8 = 0;
    qfree(pcStack_b0);
  }
  return pbVar9;
code_r0x00010018b34c:
  uVar16 = uVar16 + 1;
  puVar13 = puVar13 + 3;
  if (uVar15 <= uVar16) goto code_r0x00010018b358;
  goto code_r0x00010018b321;
}

