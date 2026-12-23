// requested: read_ioports
// resolved: read_ioports @ 10193e8e0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void read_ioports(longlong *param_1,longlong *param_2,longlong param_3,longlong *param_4)

{
  ulonglong uVar1;
  char cVar2;
  char cVar3;
  int iVar4;
  char *pcVar5;
  char *pcVar6;
  undefined1 *puVar7;
  undefined8 uVar8;
  longlong lVar9;
  ulonglong uVar10;
  ulonglong *puVar11;
  char cVar12;
  char *unaff_RBX;
  undefined *puVar13;
  char *pcVar14;
  undefined8 *puVar15;
  longlong lVar16;
  ulonglong uVar17;
  char **ppcVar18;
  int iVar19;
  longlong lVar20;
  undefined1 auStack_9a8 [32];
  int *piStack_988;
  char cStack_978;
  char cStack_977;
  char **ppcStack_970;
  ulonglong uStack_968;
  ulonglong uStack_960;
  longlong *plStack_958;
  int iStack_950;
  char *pcStack_948;
  char *pcStack_940;
  char *pcStack_938;
  longlong *plStack_930;
  uint uStack_928;
  char *pcStack_920;
  char *pcStack_918;
  char *pcStack_910;
  char *pcStack_908;
  ulonglong uStack_900;
  undefined *puStack_8f8;
  longlong lStack_8f0;
  undefined8 uStack_8e8;
  int aiStack_8e0 [2];
  longlong lStack_8d8;
  ulonglong uStack_8d0;
  longlong lStack_8c8;
  longlong *plStack_8c0;
  longlong alStack_8b8 [7];
  undefined8 uStack_880;
  longlong lStack_870;
  undefined8 uStack_868;
  undefined8 uStack_860;
  undefined1 auStack_858 [1023];
  undefined1 uStack_459;
  undefined1 auStack_458 [1023];
  undefined1 uStack_59;
  ulonglong uStack_58;
  
                    /* 0x193e8e0  1496  read_ioports */
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_9a8;
  plStack_958 = param_1;
  plStack_930 = param_2;
  lStack_8c8 = param_3;
  plStack_8c0 = param_4;
  if ((param_1 == (longlong *)0x0) || (param_3 == 0)) {
    FUN_10004c210(&UNK_101e289c8);
    goto code_r0x00010193f4bf;
  }
  if (*param_1 != 0) {
    lVar20 = param_1[1];
    if (lVar20 != 0) {
      lVar16 = 0;
      do {
        unaff_RBX = (char *)(*param_1 + lVar16);
        if (*(longlong *)(unaff_RBX + 0x38) != 0) {
          FUN_1000d95a0(unaff_RBX + 0x38,0);
          qfree(*(undefined8 *)(unaff_RBX + 0x38));
          unaff_RBX[0x38] = '\0';
          unaff_RBX[0x39] = '\0';
          unaff_RBX[0x3a] = '\0';
          unaff_RBX[0x3b] = '\0';
          unaff_RBX[0x3c] = '\0';
          unaff_RBX[0x3d] = '\0';
          unaff_RBX[0x3e] = '\0';
          unaff_RBX[0x3f] = '\0';
          unaff_RBX[0x48] = '\0';
          unaff_RBX[0x49] = '\0';
          unaff_RBX[0x4a] = '\0';
          unaff_RBX[0x4b] = '\0';
          unaff_RBX[0x4c] = '\0';
          unaff_RBX[0x4d] = '\0';
          unaff_RBX[0x4e] = '\0';
          unaff_RBX[0x4f] = '\0';
        }
        if (*(longlong *)(unaff_RBX + 0x20) != 0) {
          unaff_RBX[0x28] = '\0';
          unaff_RBX[0x29] = '\0';
          unaff_RBX[0x2a] = '\0';
          unaff_RBX[0x2b] = '\0';
          unaff_RBX[0x2c] = '\0';
          unaff_RBX[0x2d] = '\0';
          unaff_RBX[0x2e] = '\0';
          unaff_RBX[0x2f] = '\0';
          qfree();
          unaff_RBX[0x20] = '\0';
          unaff_RBX[0x21] = '\0';
          unaff_RBX[0x22] = '\0';
          unaff_RBX[0x23] = '\0';
          unaff_RBX[0x24] = '\0';
          unaff_RBX[0x25] = '\0';
          unaff_RBX[0x26] = '\0';
          unaff_RBX[0x27] = '\0';
          unaff_RBX[0x30] = '\0';
          unaff_RBX[0x31] = '\0';
          unaff_RBX[0x32] = '\0';
          unaff_RBX[0x33] = '\0';
          unaff_RBX[0x34] = '\0';
          unaff_RBX[0x35] = '\0';
          unaff_RBX[0x36] = '\0';
          unaff_RBX[0x37] = '\0';
        }
        if (*(longlong *)(unaff_RBX + 8) != 0) {
          unaff_RBX[0x10] = '\0';
          unaff_RBX[0x11] = '\0';
          unaff_RBX[0x12] = '\0';
          unaff_RBX[0x13] = '\0';
          unaff_RBX[0x14] = '\0';
          unaff_RBX[0x15] = '\0';
          unaff_RBX[0x16] = '\0';
          unaff_RBX[0x17] = '\0';
          qfree();
          unaff_RBX[8] = '\0';
          unaff_RBX[9] = '\0';
          unaff_RBX[10] = '\0';
          unaff_RBX[0xb] = '\0';
          unaff_RBX[0xc] = '\0';
          unaff_RBX[0xd] = '\0';
          unaff_RBX[0xe] = '\0';
          unaff_RBX[0xf] = '\0';
          unaff_RBX[0x18] = '\0';
          unaff_RBX[0x19] = '\0';
          unaff_RBX[0x1a] = '\0';
          unaff_RBX[0x1b] = '\0';
          unaff_RBX[0x1c] = '\0';
          unaff_RBX[0x1d] = '\0';
          unaff_RBX[0x1e] = '\0';
          unaff_RBX[0x1f] = '\0';
        }
        lVar16 = lVar16 + 0x58;
        lVar20 = lVar20 + -1;
      } while (lVar20 != 0);
    }
    param_2 = plStack_930;
    param_1 = plStack_958;
    plStack_958[1] = 0;
    qfree(*plStack_958);
    *param_1 = 0;
    param_1[2] = 0;
  }
  ppcStack_970 = (char **)0x0;
  uStack_968 = 0;
  uStack_960 = 0;
  cVar2 = qisabspath(param_3);
  if (cVar2 == '\0') {
    FUN_1003b5a30(&ppcStack_970,param_3);
  }
  else {
    pcStack_948 = (char *)0x0;
    pcStack_940 = (char *)0x0;
    pcStack_938 = (char *)0x0;
    lVar20 = func_0x0001015f0e20(param_3);
    unaff_RBX = (char *)(lVar20 + 1);
    pcVar5 = (char *)0x0;
    if (unaff_RBX != (char *)0x0) {
      pcVar5 = (char *)qvector_reserve(&pcStack_948,0,unaff_RBX,1);
      pcStack_948 = pcVar5;
    }
    pcStack_940 = unaff_RBX;
    func_0x0001015f0dc6(pcVar5,param_3,lVar20);
    pcVar6 = pcStack_938;
    pcVar14 = pcStack_940;
    pcVar5 = pcStack_948;
    pcStack_948[lVar20] = '\0';
    if ((&pcStack_948 < ppcStack_970) || (ppcStack_970 + uStack_960 * 3 <= &pcStack_948)) {
      if (uStack_960 < uStack_968 + 1) {
        ppcStack_970 = (char **)qvector_reserve(&ppcStack_970,ppcStack_970,uStack_968 + 1,0x18);
      }
      ppcVar18 = ppcStack_970 + uStack_968 * 3;
      *ppcVar18 = pcStack_948;
      pcStack_948 = (char *)0x0;
      ppcVar18[1] = pcStack_940;
      pcStack_940 = (char *)0x0;
      ppcVar18[2] = pcStack_938;
      pcStack_938 = (char *)0x0;
    }
    else {
      pcStack_918 = pcStack_948;
      pcStack_948 = (char *)0x0;
      pcStack_910 = pcStack_940;
      pcStack_940 = (char *)0x0;
      pcStack_908 = pcStack_938;
      pcStack_938 = (char *)0x0;
      if (uStack_960 < uStack_968 + 1) {
        ppcStack_970 = (char **)qvector_reserve(&ppcStack_970,ppcStack_970,uStack_968 + 1,0x18);
      }
      ppcStack_970[uStack_968 * 3] = pcVar5;
      ppcStack_970[uStack_968 * 3 + 1] = pcVar14;
      ppcStack_970[uStack_968 * 3 + 2] = pcVar6;
      unaff_RBX = pcVar5;
      param_1 = plStack_958;
    }
    uStack_968 = uStack_968 + 1;
    if (pcStack_948 != (char *)0x0) {
      pcStack_940 = (char *)0x0;
      qfree();
    }
  }
  if (uStack_968 != 0) {
    if (param_2 == (longlong *)0x0) {
code_r0x00010193ebca:
      cStack_977 = '\0';
    }
    else {
      unaff_RBX = "";
      if (param_2[1] != 0) {
        unaff_RBX = (char *)*param_2;
      }
      lVar20 = func_0x0001015f0dd2(unaff_RBX,0x2f);
      if ((lVar20 != 0) && (lVar20 - (longlong)unaff_RBX != -1)) goto code_r0x00010193ebca;
      cStack_977 = '\x01';
    }
    uVar10 = CONCAT71((int7)((ulonglong)unaff_RBX >> 8),1);
    uStack_928 = (uint)uVar10;
    uStack_8d0 = 0;
    if (uStack_968 != 0) {
      do {
        cVar2 = cStack_977;
        pcStack_920 = "";
        if (ppcStack_970[uStack_8d0 * 3 + 1] != (char *)0x0) {
          pcStack_920 = ppcStack_970[uStack_8d0 * 3];
        }
        lStack_8d8 = fopenRT(pcStack_920);
        if (lStack_8d8 == 0) {
          param_3 = lStack_8c8;
          goto code_r0x00010193f44a;
        }
        iVar19 = 0;
        cVar12 = '\x01';
        cStack_978 = '\x01';
        pcStack_918 = (char *)0x0;
        pcStack_910 = (char *)0x0;
        pcStack_908 = (char *)0x0;
        lVar20 = qgetline(&pcStack_918,lStack_8d8);
        if (-1 < lVar20) {
          do {
            iVar19 = iVar19 + 1;
            iStack_950 = iVar19;
            lVar20 = qcleanline(&pcStack_918,0x3b,7);
            if (0 < lVar20) {
              pcVar5 = (char *)0x101fdda60;
              if (pcStack_910 != (char *)0x0) {
                pcVar5 = pcStack_918;
              }
              if (*pcVar5 == '.') {
                iVar19 = _strnicmp(pcStack_918 + 1,&UNK_1019b4620,7);
                pcVar5 = pcStack_918;
                if (iVar19 == 0) {
                  if (param_2 != (longlong *)0x0) {
                    if ((ulonglong)param_2[1] < 2) {
                      lVar20 = skip_spaces(pcStack_918 + 8);
                      if ((lVar20 == 0) || (lVar16 = func_0x0001015f0e20(lVar20), lVar16 == 0)) {
                        param_2[1] = 0;
                      }
                      else {
                        FUN_10002b4d0(param_2,lVar20,lVar16);
                      }
                      puVar13 = &UNK_10198c24b;
                      if (param_2[1] != 0) {
                        puVar13 = (undefined *)*param_2;
                      }
                      lVar16 = func_0x0001015f0dd2(puVar13,0x2f);
                      lVar20 = -1;
                      if (lVar16 != 0) {
                        lVar20 = lVar16 - (longlong)puVar13;
                      }
                      cStack_977 = lVar20 == -1;
                      cVar2 = cStack_977;
                      cVar12 = cStack_978;
                    }
                  }
                }
                else if (param_2 == (longlong *)0x0) {
code_r0x00010193edf2:
                  cStack_978 = '\x01';
                  cVar12 = '\x01';
                }
                else {
                  puVar13 = &UNK_10198c24b;
                  if (param_2[1] != 0) {
                    puVar13 = (undefined *)*param_2;
                  }
                  lVar20 = func_0x0001015f0e20(puVar13);
                  do {
                    pcVar14 = pcVar5 + 1;
                    pcVar5 = (char *)func_0x0001015f0dd2(pcVar14,0x2c);
                    if (pcVar5 == (char *)0x0) {
                      pcVar5 = (char *)func_0x0001015f0dd2(pcVar14,0);
                    }
                    if (((cVar2 != '\0') &&
                        (pcVar6 = (char *)func_0x0001015f0dd2(pcVar14,0x2f), pcVar6 != (char *)0x0))
                       && (pcVar6 < pcVar5)) {
                      pcVar14 = pcVar6 + 1;
                    }
                    if ((lVar20 == (longlong)pcVar5 - (longlong)pcVar14) &&
                       (iVar19 = func_0x0001015f0dde(pcVar14,puVar13), iVar19 == 0))
                    goto code_r0x00010193edf2;
                  } while (*pcVar5 != '\0');
                  cStack_978 = '\0';
                  cVar12 = '\0';
                }
              }
              else if (cVar12 != '\0') {
                uStack_459 = 0;
                uStack_59 = 0;
                uStack_900 = 0;
                piStack_988 = aiStack_8e0;
                iVar4 = qsscanf(pcStack_918,&UNK_101e28a48,auStack_858,auStack_458);
                if ((iVar4 != 2) || (cVar3 = atoea(&uStack_900,auStack_458), cVar3 == '\0')) {
                  puStack_8f8 = (undefined *)0x0;
                  lStack_8f0 = 0;
                  uStack_8e8 = 0;
                  if (plStack_8c0 == (longlong *)0x0) {
                    puStack_8f8 = (undefined *)qvector_reserve(&puStack_8f8,0,0xd,1);
                    lStack_8f0 = 0xd;
                    func_0x0001015f0dc6(puStack_8f8,&UNK_101e28a58,0xc);
                    puStack_8f8[0xc] = 0;
                  }
                  else {
                    cVar3 = (**(code **)(*plStack_8c0 + 8))
                                      (plStack_8c0,&puStack_8f8,param_1,pcStack_918);
                    if (cVar3 != '\0') {
                      uStack_928 = uStack_928 & 0xffffff00;
                      if (puStack_8f8 != (undefined *)0x0) {
                        lStack_8f0 = 0;
                        qfree();
                      }
                      goto code_r0x00010193f1da;
                    }
                  }
                  puVar13 = &UNK_10198c24b;
                  if (lStack_8f0 != 0) {
                    puVar13 = puStack_8f8;
                  }
                  FUN_10004c210(&UNK_101e28a68,pcStack_920,iVar19,puVar13);
                  if (puStack_8f8 != (undefined *)0x0) {
                    lStack_8f0 = 0;
                    qfree();
                  }
                  break;
                }
                pcVar5 = (char *)skip_spaces(pcStack_918 + aiStack_8e0[0]);
                uVar10 = 0;
                if (*pcVar5 == '\0') {
                  pcVar5 = (char *)0x0;
                }
                puVar7 = (undefined1 *)func_0x0001015f0dd2(auStack_858,0x2e);
                uVar1 = uStack_900;
                if (puVar7 == (undefined1 *)0x0) {
                  if (param_1[1] != 0) {
                    puVar11 = (ulonglong *)*param_1;
                    do {
                      if (*puVar11 == uStack_900) {
                        FUN_10004c210(&UNK_101e28a78,pcStack_920,iVar19);
                        break;
                      }
                      uVar10 = uVar10 + 1;
                      puVar11 = puVar11 + 0xb;
                    } while (uVar10 < (ulonglong)param_1[1]);
                  }
                  if (uVar10 != param_1[1]) break;
                  uVar10 = param_1[1] + 1;
                  if ((ulonglong)param_1[2] < uVar10) {
                    lVar20 = qvector_reserve(param_1,*param_1,uVar10,0x58);
                    *param_1 = lVar20;
                  }
                  puVar11 = (ulonglong *)(param_1[1] * 0x58 + *param_1);
                  *puVar11 = 0;
                  puVar11[1] = 0;
                  puVar11[2] = 0;
                  puVar11[3] = 0;
                  puVar11[4] = 0;
                  puVar11[5] = 0;
                  puVar11[6] = 0;
                  puVar11[7] = 0;
                  puVar11[8] = 0;
                  puVar11[9] = 0;
                  puVar11[10] = 0;
                  param_1[1] = param_1[1] + 1;
                  *puVar11 = uStack_900;
                  lVar20 = func_0x0001015f0e20(auStack_858);
                  if (lVar20 == 0) {
                    puVar11[2] = 0;
                  }
                  else {
                    FUN_10002b4d0(puVar11 + 1,auStack_858,lVar20);
                  }
                  if ((pcVar5 == (char *)0x0) || (lVar20 = func_0x0001015f0e20(pcVar5), lVar20 == 0)
                     ) {
                    puVar11[5] = 0;
                    param_2 = plStack_930;
                    cVar12 = cStack_978;
                  }
                  else {
                    FUN_10002b4d0(puVar11 + 4,pcVar5,lVar20);
                    param_2 = plStack_930;
                    cVar12 = cStack_978;
                  }
                }
                else {
                  *puVar7 = 0;
                  puVar7 = puVar7 + 1;
                  uVar17 = 0;
                  uVar10 = param_1[1];
                  if (uVar10 != 0) {
                    puVar15 = (undefined8 *)(*plStack_958 + 8);
                    do {
                      puVar13 = &UNK_10198c24b;
                      if (puVar15[1] != 0) {
                        puVar13 = (undefined *)*puVar15;
                      }
                      iVar19 = func_0x0001015f0e32(puVar13,auStack_858);
                      if (iVar19 == 0) goto code_r0x00010193eff4;
                      uVar17 = uVar17 + 1;
                      puVar15 = puVar15 + 0xb;
                    } while (uVar17 < uVar10);
                  }
                  if (uVar17 == uVar10) {
                    FUN_10004c210(&UNK_101e28a98,pcStack_920,iStack_950,auStack_858);
                    break;
                  }
code_r0x00010193eff4:
                  puVar11 = (ulonglong *)(*plStack_958 + 0x38 + uVar17 * 0x58);
                  uVar10 = puVar11[1];
                  iVar19 = (int)uVar1;
                  if (uVar10 <= (ulonglong)(longlong)iVar19) {
                    uVar17 = (longlong)(iVar19 + 8) & 0xfffffffffffffff8;
                    if (uVar17 != uVar10) {
                      alStack_8b8[0] = 0;
                      alStack_8b8[1] = 0;
                      alStack_8b8[2] = 0;
                      alStack_8b8[3] = 0;
                      alStack_8b8[4] = 0;
                      alStack_8b8[5] = 0;
                      if (uVar17 < uVar10) {
                        FUN_1000d95a0(puVar11,uVar17);
                      }
                      else if (uVar10 < uVar17) {
                        if ((alStack_8b8 < (longlong *)*puVar11) ||
                           ((longlong *)*puVar11 + puVar11[2] * 6 <= alStack_8b8)) {
                          FUN_1000d9850(puVar11,uVar17,alStack_8b8);
                        }
                        else {
                          uVar8 = FUN_1000c4e20(alStack_8b8 + 6,alStack_8b8);
                          FUN_1000d9850(puVar11,uVar17,uVar8);
                          if (lStack_870 != 0) {
                            uStack_868 = 0;
                            qfree();
                            lStack_870 = 0;
                            uStack_860 = 0;
                          }
                          if (alStack_8b8[6] != 0) {
                            uStack_880 = 0;
                            qfree();
                          }
                        }
                      }
                      if (alStack_8b8[3] != 0) {
                        qfree();
                      }
                      if (alStack_8b8[0] != 0) {
                        qfree();
                      }
                    }
                  }
                  lVar16 = (longlong)iVar19 * 0x30;
                  lVar20 = *puVar11 + lVar16;
                  if (1 < *(ulonglong *)(lVar20 + 8)) {
                    FUN_10004c210(&UNK_101e28ab8,pcStack_920,iStack_950,uVar1 & 0xffffffff);
                    break;
                  }
                  if ((puVar7 == (undefined1 *)0x0) ||
                     (lVar9 = func_0x0001015f0e20(puVar7), lVar9 == 0)) {
                    *(undefined8 *)(lVar20 + 8) = 0;
                  }
                  else {
                    FUN_10002b4d0(lVar20,puVar7,lVar9);
                  }
                  uVar10 = *puVar11;
                  if ((pcVar5 == (char *)0x0) || (lVar20 = func_0x0001015f0e20(pcVar5), lVar20 == 0)
                     ) {
                    *(undefined8 *)(uVar10 + 0x20 + lVar16) = 0;
                    param_2 = plStack_930;
                    cVar2 = cStack_977;
                    cVar12 = cStack_978;
                  }
                  else {
                    FUN_10002b4d0(lVar16 + 0x18 + uVar10,pcVar5,lVar20);
                    param_2 = plStack_930;
                    cVar2 = cStack_977;
                    cVar12 = cStack_978;
                  }
                }
              }
            }
code_r0x00010193f1da:
            lVar20 = qgetline(&pcStack_918,lStack_8d8);
            if (lVar20 < 0) break;
            param_1 = plStack_958;
            iVar19 = iStack_950;
          } while( true );
        }
        qfclose(lStack_8d8);
        if (pcStack_918 != (char *)0x0) {
          pcStack_910 = (char *)0x0;
          qfree();
        }
        uStack_8d0 = uStack_8d0 + 1;
        param_2 = plStack_930;
        if (uStack_968 <= uStack_8d0) goto code_r0x00010193f262;
        param_1 = plStack_958;
      } while( true );
    }
    goto code_r0x00010193f26c;
  }
code_r0x00010193f44a:
  FUN_10004c210(&UNK_101e28a08,param_3);
  if (ppcStack_970 == (char **)0x0) goto code_r0x00010193f4bf;
  ppcVar18 = ppcStack_970;
  if (uStack_968 != 0) {
    lVar20 = 0;
    uVar10 = uStack_968;
    do {
      if (*(longlong *)((longlong)ppcVar18 + lVar20) != 0) {
        *(undefined8 *)((longlong)ppcVar18 + lVar20 + 8) = 0;
        qfree();
        *(undefined8 *)((longlong)ppcVar18 + lVar20) = 0;
        *(undefined8 *)((longlong)ppcVar18 + lVar20 + 0x10) = 0;
        ppcVar18 = ppcStack_970;
      }
      lVar20 = lVar20 + 0x18;
      uVar10 = uVar10 - 1;
    } while (uVar10 != 0);
  }
code_r0x00010193f4a1:
  uStack_968 = 0;
  qfree(ppcVar18);
code_r0x00010193f4bf:
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_9a8);
  return;
code_r0x00010193f262:
  uVar10 = (ulonglong)uStack_928;
  param_3 = lStack_8c8;
code_r0x00010193f26c:
  cVar2 = (char)uVar10;
  puVar13 = &UNK_10198c24b;
  if (param_2 != (longlong *)0x0) {
    uVar10 = param_2[1] - 1;
    if (param_2[1] == 0) {
      uVar10 = 0;
    }
    if ((7 < uVar10) && (iVar19 = strncmp(uVar10 + *param_2 + -8,&UNK_101e28ae0,8), iVar19 == 0)) {
      cVar2 = '\0';
    }
  }
  if ((plStack_958[1] != 0) || (cVar2 == '\0')) {
    if (ppcStack_970 != (char **)0x0) {
      ppcVar18 = ppcStack_970;
      if (uStack_968 != 0) {
        lVar20 = 0;
        uVar10 = uStack_968;
        do {
          if (*(longlong *)((longlong)ppcVar18 + lVar20) != 0) {
            *(undefined8 *)((longlong)ppcVar18 + lVar20 + 8) = 0;
            qfree();
            *(undefined8 *)((longlong)ppcVar18 + lVar20) = 0;
            *(undefined8 *)((longlong)ppcVar18 + lVar20 + 0x10) = 0;
            ppcVar18 = ppcStack_970;
          }
          lVar20 = lVar20 + 0x18;
          uVar10 = uVar10 - 1;
        } while (uVar10 != 0);
      }
      uStack_968 = 0;
      qfree(ppcVar18);
    }
    goto code_r0x00010193f4bf;
  }
  if (param_2 == (longlong *)0x0) {
    puVar13 = &UNK_1019b7508;
  }
  else if (param_2[1] != 0) {
    puVar13 = (undefined *)*param_2;
  }
  FUN_10004c210(&UNK_101e28af0,puVar13,param_3);
  if (ppcStack_970 == (char **)0x0) goto code_r0x00010193f4bf;
  ppcVar18 = ppcStack_970;
  if (uStack_968 != 0) {
    lVar20 = 0;
    uVar10 = uStack_968;
    do {
      if (*(longlong *)((longlong)ppcVar18 + lVar20) != 0) {
        *(undefined8 *)((longlong)ppcVar18 + lVar20 + 8) = 0;
        qfree();
        *(undefined8 *)((longlong)ppcVar18 + lVar20) = 0;
        *(undefined8 *)((longlong)ppcVar18 + lVar20 + 0x10) = 0;
        ppcVar18 = ppcStack_970;
      }
      lVar20 = lVar20 + 0x18;
      uVar10 = uVar10 - 1;
    } while (uVar10 != 0);
  }
  goto code_r0x00010193f4a1;
}

