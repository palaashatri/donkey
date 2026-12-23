// requested: set_idcv_slice
// resolved: set_idcv_slice @ 100347910


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_idcv_slice(char *param_1,longlong *****param_2,longlong *****param_3,longlong *****param_4,
                   byte param_5)

{
  code *pcVar1;
  longlong *****ppppplVar2;
  char cVar3;
  int iVar4;
  longlong lVar5;
  undefined1 *puVar6;
  longlong lVar7;
  undefined *puVar8;
  undefined8 uVar9;
  undefined8 *puVar10;
  longlong *****ppppplVar11;
  longlong *plVar12;
  longlong *****ppppplVar13;
  longlong *****ppppplVar14;
  longlong ***ppplVar15;
  longlong ****pppplVar16;
  undefined *puVar17;
  ulonglong uVar18;
  longlong ****pppplVar19;
  longlong ****pppplVar20;
  longlong ***ppplVar21;
  ulonglong uVar22;
  longlong *****ppppplVar23;
  longlong ****pppplVar24;
  int iVar25;
  ulonglong uVar26;
  undefined1 auStack_198 [32];
  longlong *****ppppplStack_178;
  longlong lStack_170;
  longlong *****ppppplStack_168;
  uint uStack_160;
  undefined4 uStack_15c;
  longlong *****ppppplStack_148;
  longlong *****ppppplStack_138;
  uint uStack_130;
  undefined4 uStack_12c;
  longlong *****ppppplStack_128;
  longlong lStack_120;
  undefined1 *puStack_118;
  undefined8 uStack_110;
  undefined8 uStack_108;
  undefined *puStack_100;
  longlong lStack_f8;
  longlong lStack_f0;
  longlong *****ppppplStack_e8;
  undefined8 uStack_e0;
  longlong *****ppppplStack_d8;
  undefined8 uStack_d0;
  undefined *puStack_c8;
  longlong lStack_c0;
  undefined8 uStack_b8;
  longlong *****ppppplStack_b0;
  longlong ****pppplStack_a8;
  undefined1 auStack_a0 [8];
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  longlong *****appppplStack_80 [2];
  undefined1 auStack_70 [32];
  ulonglong uStack_50;
  
                    /* 0x347910  1645  set_idcv_slice */
  uStack_50 = _DAT_101fb7140 ^ (ulonglong)auStack_198;
  cVar3 = *param_1;
  ppppplStack_148 = param_2;
  ppppplStack_d8 = param_4;
  ppppplStack_b0 = param_3;
  if (cVar3 != '\x05') {
    do {
      if (cVar3 == '\a') {
        ppppplVar14 = (longlong *****)(*(longlong *)(param_1 + 0x10) + -1);
        if (*(longlong *)(param_1 + 0x10) == 0) {
          ppppplVar14 = (longlong *****)0x0;
        }
        ppppplVar11 = ppppplStack_148;
        if ((longlong)ppppplStack_148 < 0) {
          ppppplVar11 = (longlong *****)((longlong)ppppplStack_148 + (longlong)ppppplVar14);
        }
        ppppplVar13 = (longlong *****)0x0;
        if (-1 < (longlong)ppppplVar11) {
          ppppplVar13 = ppppplVar11;
        }
        if (ppppplVar14 < ppppplVar13) {
          ppppplVar13 = ppppplVar14;
        }
        ppppplVar11 = (longlong *****)((longlong)ppppplVar13 + 1);
        if ((param_5 & 1) == 0) {
          ppppplVar11 = ppppplStack_b0;
        }
        if ((longlong)ppppplVar11 < 0) {
          ppppplVar11 = (longlong *****)((longlong)ppppplVar11 + (longlong)ppppplVar14);
        }
        ppppplVar23 = (longlong *****)0x0;
        if (-1 < (longlong)ppppplVar11) {
          ppppplVar23 = ppppplVar11;
        }
        if (ppppplVar14 < ppppplVar23) {
          ppppplVar23 = ppppplVar14;
        }
        if (ppppplVar23 < ppppplVar13) {
          ppppplVar23 = ppppplVar13;
        }
        auStack_a0[0] = 2;
        uStack_90 = 0;
        uStack_88 = 0;
        uStack_98 = 0;
        if (*(char *)param_4 != '\a') {
          iVar25 = copy_idcv(auStack_a0,param_4);
          if ((iVar25 != 0) || (iVar25 = idcv_string(auStack_a0), iVar25 != 0)) {
            FUN_100048ec0(auStack_a0);
            goto code_r0x000100348668;
          }
          param_4 = (longlong *****)auStack_a0;
          ppppplStack_d8 = param_4;
        }
        uVar18 = (longlong)param_4[2] - 1;
        if (param_4[2] == (longlong ****)0x0) {
          uVar18 = 0;
        }
        uVar26 = (longlong)ppppplVar23 - (longlong)ppppplVar13;
        if (uVar18 < uVar26) {
          ppppplVar14 = (longlong *****)(*(longlong *)(param_1 + 0x10) + -1);
          if (*(longlong *)(param_1 + 0x10) == 0) {
            ppppplVar14 = (longlong *****)0x0;
          }
          ppppplStack_138 = ppppplVar13;
          if ((ppppplVar13 < ppppplVar14) && (uVar26 - uVar18 != 0)) {
            ppppplVar11 = (longlong *****)((uVar26 - uVar18) + (longlong)ppppplVar13);
            if (ppppplVar11 < ppppplVar14) {
              func_0x0001015f0dc6(*(longlong *)(param_1 + 8) + (longlong)ppppplVar13,
                                  (longlong)ppppplVar11 + *(longlong *)(param_1 + 8),
                                  (longlong)ppppplVar14 - (longlong)ppppplVar11);
              ppppplStack_138 =
                   (longlong *****)
                   ((longlong)ppppplVar13 + ((longlong)ppppplVar14 - (longlong)ppppplVar11));
            }
            FUN_10002ca00(param_1 + 8,(longlong)ppppplStack_138 + 1);
            *(undefined1 *)((longlong)ppppplStack_138 + *(longlong *)(param_1 + 8)) = 0;
          }
        }
        ppppplVar14 = ppppplStack_d8;
        uVar22 = uVar26;
        if (uVar18 < uVar26) {
          uVar22 = uVar18;
        }
        func_0x0001015f0de4(*(longlong *)(param_1 + 8) + (longlong)ppppplVar13,ppppplStack_d8[1],
                            uVar22);
        if (uVar26 < uVar18) {
          if ((ppppplVar14[2] == (longlong ****)0x0) && (uVar26 == 0)) {
            puVar8 = &UNK_101996a79;
          }
          else {
            puVar8 = (undefined *)((longlong)ppppplVar14[1] + uVar26);
          }
          lVar5 = uVar18 - uVar26;
          ppppplVar14 = (longlong *****)(*(longlong *)(param_1 + 0x10) + -1);
          if (*(longlong *)(param_1 + 0x10) == 0) {
            ppppplVar14 = (longlong *****)0x0;
          }
          FUN_10002ca00(param_1 + 8,(longlong)ppppplVar14 + lVar5 + 1);
          *(undefined1 *)((longlong)ppppplVar14 + *(longlong *)(param_1 + 8) + lVar5) = 0;
          if (ppppplVar23 < ppppplVar14) {
            func_0x0001015f0dc6(lVar5 + *(longlong *)(param_1 + 8) + (longlong)ppppplVar23,
                                *(longlong *)(param_1 + 8) + (longlong)ppppplVar23,
                                (longlong)ppppplVar14 - (longlong)ppppplVar23);
            ppppplVar14 = ppppplVar23;
          }
          func_0x0001015f0dc6(*(longlong *)(param_1 + 8) + (longlong)ppppplVar14,puVar8,lVar5);
        }
        FUN_100048ec0(auStack_a0);
        goto code_r0x000100348668;
      }
      if (cVar3 != '\n') {
        func_0x0001003b4090(0x620);
        goto code_r0x000100348668;
      }
      param_1 = (char *)deref_idcv(param_1,0);
      if (param_1 == (char *)0x0) {
        get_qerrno();
        goto code_r0x000100348668;
      }
      cVar3 = *param_1;
    } while (cVar3 != '\x05');
  }
  if ((param_5 & 1) == 0) {
    ppppplStack_178 = (longlong *****)0x0;
    lStack_170 = 0;
    ppppplStack_178 = (longlong *****)FUN_1015ef998(0x48);
    *ppppplStack_178 = (longlong ****)ppppplStack_178;
    ppppplStack_178[1] = (longlong ****)ppppplStack_178;
    ppppplStack_178[2] = (longlong ****)ppppplStack_178;
    *(undefined2 *)(ppppplStack_178 + 3) = 0x101;
    if (*(char *)param_4 == '\x05') {
      pppplVar16 = param_4[1];
      puStack_118 = (undefined1 *)0x0;
      uStack_110 = 0;
      uStack_108 = 0;
      FUN_10002b4d0(&puStack_118,&UNK_10198f648,1);
      lVar5 = FUN_10007ee80(pppplVar16,&puStack_c8,&puStack_118);
      ppppplVar14 = *(longlong ******)(lVar5 + 0x10);
      ppppplStack_138 = ppppplVar14;
      if (puStack_118 != (undefined1 *)0x0) {
        uStack_110 = 0;
        qfree();
      }
      if (ppppplVar14 != (longlong *****)*pppplVar16) {
        do {
          pppplVar24 = (longlong ****)&UNK_10198c24b;
          if (ppppplVar14[5] != (longlong ****)0x0) {
            pppplVar24 = ppppplVar14[4];
          }
          cVar3 = *(char *)pppplVar24;
          if (cVar3 == '\0') break;
          if (cVar3 == '0') {
            if (*(char *)((longlong)pppplVar24 + 1) != '\0') break;
          }
          else {
            pppplVar19 = pppplVar24;
            do {
              if ((cVar3 < '\0') || (iVar25 = isdigit(cVar3), iVar25 == 0))
              goto code_r0x000100347c95;
              pppplVar19 = (longlong ****)((longlong)pppplVar19 + 1);
              cVar3 = *(char *)pppplVar19;
            } while (cVar3 != '\0');
          }
          qsscanf(pppplVar24,&UNK_10198f768,&pppplStack_a8);
          ppppplVar23 = ppppplStack_178;
          ppppplVar11 = (longlong *****)ppppplStack_178[1];
          uStack_160 = 0;
          cVar3 = *(char *)((longlong)ppppplVar11 + 0x19);
          ppppplStack_168 = ppppplVar11;
          ppppplVar13 = ppppplStack_178;
          while (ppppplVar2 = ppppplVar11, cVar3 == '\0') {
            if (pppplStack_a8 <= ppppplVar2[4]) {
              ppppplVar11 = ppppplVar2;
              ppppplVar13 = ppppplVar2;
            }
            else {
              ppppplVar11 = ppppplVar2 + 2;
            }
            uStack_160 = (uint)(pppplStack_a8 <= ppppplVar2[4]);
            cVar3 = *(char *)((longlong)*ppppplVar11 + 0x19);
            ppppplVar11 = (longlong *****)*ppppplVar11;
            ppppplStack_168 = ppppplVar2;
          }
          if ((*(char *)((longlong)ppppplVar13 + 0x19) != '\0') || (pppplStack_a8 < ppppplVar13[4]))
          {
            if (lStack_170 == 0x38e38e38e38e38e) goto code_r0x00010034868e;
            ppppplStack_d8 = (longlong *****)&ppppplStack_178;
            uStack_d0 = 0;
            puVar10 = (undefined8 *)FUN_1015ef998(0x48);
            puVar10[4] = pppplStack_a8;
            *(undefined1 *)(puVar10 + 5) = 2;
            puVar10[7] = 0;
            puVar10[8] = 0;
            puVar10[6] = 0;
            *puVar10 = ppppplVar23;
            puVar10[1] = ppppplVar23;
            puVar10[2] = ppppplVar23;
            *(undefined2 *)(puVar10 + 3) = 0;
            uStack_d0 = 0;
            ppppplStack_e8 = ppppplStack_168;
            uStack_e0 = CONCAT44(uStack_15c,uStack_160);
            ppppplVar13 = (longlong *****)
                          func_0x00010002b020(&ppppplStack_178,&ppppplStack_e8,puVar10);
          }
          copy_idcv(ppppplVar13 + 5,ppppplVar14 + 7);
          func_0x00010002a940(&ppppplStack_138);
          ppppplVar14 = ppppplStack_138;
        } while (ppppplStack_138 != (longlong *****)*pppplVar16);
      }
code_r0x000100347c95:
      ppppplVar11 = ppppplStack_b0;
      ppppplVar14 = *(longlong ******)(param_1 + 8);
      iVar25 = 0;
      if (-1 < (longlong)ppppplStack_b0 - (longlong)ppppplStack_148) {
        iVar25 = (int)((longlong)ppppplStack_b0 - (longlong)ppppplStack_148);
      }
      iVar25 = (int)lStack_170 - iVar25;
      ppppplStack_d8 = (longlong *****)CONCAT44(ppppplStack_d8._4_4_,iVar25);
      ppppplStack_138 = ppppplVar14;
      if (iVar25 != 0) {
        ppppplStack_128 = (longlong *****)0x0;
        lStack_120 = 0;
        ppppplStack_128 = (longlong *****)FUN_1015ef998(0x58);
        *ppppplStack_128 = (longlong ****)ppppplStack_128;
        ppppplStack_128[1] = (longlong ****)ppppplStack_128;
        ppppplStack_128[2] = (longlong ****)ppppplStack_128;
        *(undefined2 *)(ppppplStack_128 + 3) = 0x101;
        puStack_118 = (undefined1 *)0x0;
        uStack_110 = 0;
        uStack_108 = 0;
        puVar6 = (undefined1 *)qvector_reserve(&puStack_118,0,2,1);
        uStack_110 = 2;
        *puVar6 = 0x30;
        puVar6[1] = 0;
        pppplVar16 = *ppppplVar14;
        pppplVar24 = pppplVar16;
        pppplVar19 = (longlong ****)pppplVar16[1];
        puStack_118 = puVar6;
        if (*(char *)((longlong)pppplVar16[1] + 0x19) == '\0') {
          do {
            pppplVar24 = pppplVar19;
            ppplVar15 = (longlong ***)&UNK_10198c24b;
            if (pppplVar24[5] != (longlong ***)0x0) {
              ppplVar15 = pppplVar24[4];
            }
            iVar25 = func_0x0001015f0e32(ppplVar15,puVar6);
            if (iVar25 < 0) {
              pppplVar20 = pppplVar24 + 2;
              pppplVar24 = pppplVar16;
            }
            else {
              pppplVar20 = pppplVar24;
            }
            pppplVar16 = pppplVar24;
            pppplVar19 = (longlong ****)*pppplVar20;
          } while (*(char *)((longlong)*pppplVar20 + 0x19) == '\0');
          iVar25 = (int)ppppplStack_d8;
        }
        if (puVar6 != (undefined1 *)0x0) {
          uStack_110 = 0;
          qfree(puVar6);
          puStack_118 = (undefined1 *)0x0;
          uStack_108 = 0;
        }
        if (pppplVar24 != *ppppplVar14) {
          while( true ) {
            ppplVar15 = (longlong ***)&UNK_10198c24b;
            if (pppplVar24[5] != (longlong ***)0x0) {
              ppplVar15 = pppplVar24[4];
            }
            cVar3 = *(char *)ppplVar15;
            if (cVar3 == '\0') break;
            if (cVar3 == '0') {
              if (*(char *)((longlong)ppplVar15 + 1) != '\0') break;
            }
            else {
              ppplVar21 = ppplVar15;
              do {
                if ((cVar3 < '\0') || (iVar4 = isdigit(cVar3), iVar4 == 0))
                goto code_r0x000100348061;
                ppplVar21 = (longlong ***)((longlong)ppplVar21 + 1);
                cVar3 = *(char *)ppplVar21;
              } while (cVar3 != '\0');
            }
            qsscanf(ppplVar15,&UNK_10198f768,appppplStack_80);
            if (appppplStack_80[0] < ppppplStack_148) {
              pppplVar16 = (longlong ****)pppplVar24[2];
              if (*(char *)((longlong)pppplVar16 + 0x19) == '\0') {
                cVar3 = *(char *)((longlong)*pppplVar16 + 0x19);
                pppplVar24 = pppplVar16;
                pppplVar16 = (longlong ****)*pppplVar16;
                while (cVar3 == '\0') {
                  cVar3 = *(char *)((longlong)*pppplVar16 + 0x19);
                  pppplVar24 = pppplVar16;
                  pppplVar16 = (longlong ****)*pppplVar16;
                }
              }
              else {
                cVar3 = *(char *)((longlong)pppplVar24[1] + 0x19);
                pppplVar19 = (longlong ****)pppplVar24[1];
                pppplVar16 = pppplVar24;
                while ((pppplVar24 = pppplVar19, cVar3 == '\0' &&
                       (pppplVar16 == (longlong ****)pppplVar24[2]))) {
                  cVar3 = *(char *)((longlong)pppplVar24[1] + 0x19);
                  pppplVar19 = (longlong ****)pppplVar24[1];
                  pppplVar16 = pppplVar24;
                }
              }
            }
            else {
              if (ppppplVar11 <= appppplStack_80[0]) {
                qsnprintf(auStack_70,0x20,&UNK_10198f768,
                          (longlong)iVar25 + (longlong)appppplStack_80[0]);
                puStack_c8 = (undefined *)0x0;
                lStack_c0 = 0;
                uStack_b8 = 0;
                uVar9 = func_0x0001015f0e20(auStack_70);
                FUN_10002b4d0(&puStack_c8,auStack_70,uVar9);
                lVar5 = lStack_c0;
                puVar8 = puStack_c8;
                ppppplVar13 = ppppplStack_128;
                ppppplVar14 = (longlong *****)ppppplStack_128[1];
                uStack_160 = 0;
                cVar3 = *(char *)((longlong)ppppplVar14 + 0x19);
                ppppplStack_168 = ppppplVar14;
                ppppplVar11 = ppppplStack_128;
                while (cVar3 == '\0') {
                  puVar17 = &UNK_10198c24b;
                  if (lVar5 != 0) {
                    puVar17 = puVar8;
                  }
                  pppplVar16 = (longlong ****)&UNK_10198c24b;
                  if (ppppplVar14[5] != (longlong ****)0x0) {
                    pppplVar16 = ppppplVar14[4];
                  }
                  ppppplStack_168 = ppppplVar14;
                  iVar25 = func_0x0001015f0e32(pppplVar16,puVar17);
                  if (-1 < iVar25) {
                    ppppplVar11 = ppppplVar14;
                  }
                  else {
                    ppppplVar14 = ppppplVar14 + 2;
                  }
                  uStack_160 = (uint)(-1 < iVar25);
                  ppppplVar14 = (longlong *****)*ppppplVar14;
                  cVar3 = *(char *)((longlong)ppppplVar14 + 0x19);
                }
                if (*(char *)((longlong)ppppplVar11 + 0x19) == '\0') {
                  pppplVar16 = (longlong ****)&UNK_10198c24b;
                  if (ppppplVar11[5] != (longlong ****)0x0) {
                    pppplVar16 = ppppplVar11[4];
                  }
                  puVar17 = &UNK_10198c24b;
                  if (lVar5 != 0) {
                    puVar17 = puVar8;
                  }
                  iVar25 = func_0x0001015f0e32(puVar17,pppplVar16);
                  if (iVar25 < 0) goto code_r0x000100348376;
                }
                else {
code_r0x000100348376:
                  if (lStack_120 == 0x2e8ba2e8ba2e8ba) goto code_r0x00010034869a;
                  ppppplStack_e8 = (longlong *****)&ppppplStack_128;
                  uStack_e0 = 0;
                  puVar10 = (undefined8 *)FUN_1015ef998(0x58);
                  puVar10[4] = puStack_c8;
                  puStack_c8 = (undefined *)0x0;
                  puVar10[5] = lStack_c0;
                  lStack_c0 = 0;
                  puVar10[6] = uStack_b8;
                  uStack_b8 = 0;
                  *(undefined1 *)(puVar10 + 7) = 2;
                  puVar10[9] = 0;
                  puVar10[10] = 0;
                  puVar10[8] = 0;
                  *puVar10 = ppppplVar13;
                  puVar10[1] = ppppplVar13;
                  puVar10[2] = ppppplVar13;
                  *(undefined2 *)(puVar10 + 3) = 0;
                  uStack_e0 = 0;
                  ppppplVar11 = (longlong *****)
                                func_0x00010002b020(&ppppplStack_128,&ppppplStack_168,puVar10);
                }
                copy_idcv(ppppplVar11 + 7,pppplVar24 + 7);
                if (puStack_c8 != (undefined *)0x0) {
                  lStack_c0 = 0;
                  qfree();
                }
                ppppplVar14 = ppppplStack_138;
                ppppplVar11 = ppppplStack_b0;
              }
              pppplVar24 = (longlong ****)FUN_10033db30(ppppplVar14,pppplVar24);
            }
            if (pppplVar24 == *ppppplVar14) break;
            iVar25 = (int)ppppplStack_d8;
          }
        }
code_r0x000100348061:
        FUN_10033d1c0(ppppplVar14,*ppppplStack_128);
        cVar3 = *(char *)((longlong)ppppplStack_128[1] + 0x19);
        pppplVar16 = ppppplStack_128[1];
        while (cVar3 == '\0') {
          FUN_10033cde0(&ppppplStack_128,&ppppplStack_128,pppplVar16[2]);
          pppplVar24 = (longlong ****)*pppplVar16;
          free_idcv(pppplVar16 + 7);
          if (pppplVar16[4] != (longlong ***)0x0) {
            pppplVar16[5] = (longlong ***)0x0;
            qfree();
            pppplVar16[4] = (longlong ***)0x0;
            pppplVar16[6] = (longlong ***)0x0;
          }
          func_0x0001015ef9d4(pppplVar16,0x58);
          pppplVar16 = pppplVar24;
          cVar3 = *(char *)((longlong)pppplVar24 + 0x19);
        }
        func_0x0001015ef9d4(ppppplStack_128,0x58);
      }
      ppppplVar11 = (longlong *****)*ppppplStack_178;
      if (ppppplVar11 != ppppplStack_178) {
        do {
          qsnprintf(auStack_70,0x20,&UNK_10198f768,ppppplStack_148);
          puStack_100 = (undefined *)0x0;
          lStack_f8 = 0;
          lStack_f0 = 0;
          lVar7 = func_0x0001015f0e20(auStack_70);
          lVar5 = lVar7 + 1;
          puVar8 = (undefined *)0x0;
          if (lVar5 != 0) {
            puVar8 = (undefined *)qvector_reserve(&puStack_100,0,lVar5,1);
            puStack_100 = puVar8;
          }
          lStack_f8 = lVar5;
          func_0x0001015f0dc6(puVar8,auStack_70,lVar7);
          lVar5 = lStack_f8;
          puVar8 = puStack_100;
          puStack_100[lVar7] = 0;
          ppppplVar13 = (longlong *****)*ppppplVar14;
          ppppplVar14 = (longlong *****)ppppplVar13[1];
          uStack_160 = 0;
          cVar3 = *(char *)((longlong)ppppplVar14 + 0x19);
          ppppplStack_168 = ppppplVar14;
          while (cVar3 == '\0') {
            puVar17 = &UNK_10198c24b;
            if (lVar5 != 0) {
              puVar17 = puVar8;
            }
            pppplVar16 = (longlong ****)&UNK_10198c24b;
            if (ppppplVar14[5] != (longlong ****)0x0) {
              pppplVar16 = ppppplVar14[4];
            }
            ppppplStack_168 = ppppplVar14;
            iVar25 = func_0x0001015f0e32(pppplVar16,puVar17);
            if (-1 < iVar25) {
              ppppplVar13 = ppppplVar14;
            }
            else {
              ppppplVar14 = ppppplVar14 + 2;
            }
            uStack_160 = (uint)(-1 < iVar25);
            ppppplVar14 = (longlong *****)*ppppplVar14;
            cVar3 = *(char *)((longlong)ppppplVar14 + 0x19);
          }
          if (*(char *)((longlong)ppppplVar13 + 0x19) == '\0') {
            pppplVar16 = (longlong ****)&UNK_10198c24b;
            if (ppppplVar13[5] != (longlong ****)0x0) {
              pppplVar16 = ppppplVar13[4];
            }
            puVar17 = &UNK_10198c24b;
            if (lVar5 != 0) {
              puVar17 = puVar8;
            }
            iVar25 = func_0x0001015f0e32(puVar17,pppplVar16);
            if (iVar25 < 0) goto code_r0x0001003484ab;
            ppppplVar14 = ppppplStack_138;
          }
          else {
code_r0x0001003484ab:
            ppppplVar14 = ppppplStack_138;
            if (ppppplStack_138[1] == (longlong ****)0x2e8ba2e8ba2e8ba) {
              FUN_10002b360();
code_r0x00010034868e:
              FUN_10002b360();
              pcVar1 = (code *)swi(3);
              (*pcVar1)();
              return;
            }
            pppplVar16 = *ppppplStack_138;
            ppppplStack_e8 = ppppplStack_138;
            uStack_e0 = 0;
            plVar12 = (longlong *)FUN_1015ef998(0x58);
            plVar12[4] = (longlong)puStack_100;
            puStack_100 = (undefined *)0x0;
            plVar12[5] = lStack_f8;
            lStack_f8 = 0;
            plVar12[6] = lStack_f0;
            lStack_f0 = 0;
            *(undefined1 *)(plVar12 + 7) = 2;
            plVar12[9] = 0;
            plVar12[10] = 0;
            plVar12[8] = 0;
            *plVar12 = (longlong)pppplVar16;
            plVar12[1] = (longlong)pppplVar16;
            plVar12[2] = (longlong)pppplVar16;
            *(undefined2 *)(plVar12 + 3) = 0;
            uStack_e0 = 0;
            ppppplVar13 = (longlong *****)func_0x00010002b020(ppppplVar14,&ppppplStack_168,plVar12);
          }
          copy_idcv(ppppplVar13 + 7,ppppplVar11 + 5);
          if (puStack_100 != (undefined *)0x0) {
            lStack_f8 = 0;
            qfree();
          }
          ppppplVar13 = (longlong *****)ppppplVar11[2];
          if (*(char *)((longlong)ppppplVar13 + 0x19) == '\0') {
            cVar3 = *(char *)((longlong)*ppppplVar13 + 0x19);
            ppppplVar11 = ppppplVar13;
            ppppplVar13 = (longlong *****)*ppppplVar13;
            while (cVar3 == '\0') {
              cVar3 = *(char *)((longlong)*ppppplVar13 + 0x19);
              ppppplVar11 = ppppplVar13;
              ppppplVar13 = (longlong *****)*ppppplVar13;
            }
          }
          else {
            cVar3 = *(char *)((longlong)ppppplVar11[1] + 0x19);
            ppppplVar23 = (longlong *****)ppppplVar11[1];
            ppppplVar13 = ppppplVar11;
            while ((ppppplVar11 = ppppplVar23, cVar3 == '\0' &&
                   (ppppplVar13 == (longlong *****)ppppplVar11[2]))) {
              cVar3 = *(char *)((longlong)ppppplVar11[1] + 0x19);
              ppppplVar23 = (longlong *****)ppppplVar11[1];
              ppppplVar13 = ppppplVar11;
            }
          }
          ppppplStack_148 = (longlong *****)((longlong)ppppplStack_148 + 1);
        } while (ppppplVar11 != ppppplStack_178);
      }
      cVar3 = *(char *)((longlong)ppppplStack_178[1] + 0x19);
      pppplVar16 = ppppplStack_178[1];
      while (cVar3 == '\0') {
        FUN_10023f2d0(&ppppplStack_178,&ppppplStack_178,pppplVar16[2]);
        pppplVar24 = (longlong ****)*pppplVar16;
        free_idcv(pppplVar16 + 5);
        func_0x0001015ef9d4(pppplVar16,0x48);
        pppplVar16 = pppplVar24;
        cVar3 = *(char *)((longlong)pppplVar24 + 0x19);
      }
      func_0x0001015ef9d4(ppppplStack_178,0x48);
    }
    else {
      if (*(char *)param_4 == '\a') {
        iVar25 = 0;
        do {
          ppppplVar14 = ppppplStack_178;
          pppplVar24 = (longlong ****)(longlong)iVar25;
          pppplVar16 = (longlong ****)((longlong)param_4[2] - 1);
          if (param_4[2] == (longlong ****)0x0) {
            pppplVar16 = (longlong ****)0x0;
          }
          if (pppplVar16 <= pppplVar24) goto code_r0x000100347c95;
          ppppplVar11 = (longlong *****)ppppplStack_178[1];
          uStack_160 = 0;
          cVar3 = *(char *)((longlong)ppppplVar11 + 0x19);
          ppppplStack_168 = ppppplVar11;
          ppppplVar13 = ppppplStack_178;
          while (ppppplVar23 = ppppplVar11, cVar3 == '\0') {
            if (pppplVar24 <= ppppplVar23[4]) {
              ppppplVar11 = ppppplVar23;
              ppppplVar13 = ppppplVar23;
            }
            else {
              ppppplVar11 = ppppplVar23 + 2;
            }
            uStack_160 = (uint)(pppplVar24 <= ppppplVar23[4]);
            cVar3 = *(char *)((longlong)*ppppplVar11 + 0x19);
            ppppplVar11 = (longlong *****)*ppppplVar11;
            ppppplStack_168 = ppppplVar23;
          }
          if ((*(char *)((longlong)ppppplVar13 + 0x19) != '\0') || (pppplVar24 < ppppplVar13[4])) {
            if (lStack_170 == 0x38e38e38e38e38e) goto code_r0x000100348694;
            ppppplStack_e8 = (longlong *****)&ppppplStack_178;
            uStack_e0 = 0;
            puVar10 = (undefined8 *)FUN_1015ef998(0x48);
            puVar10[4] = pppplVar24;
            *(undefined1 *)(puVar10 + 5) = 2;
            puVar10[7] = 0;
            puVar10[8] = 0;
            puVar10[6] = 0;
            *puVar10 = ppppplVar14;
            puVar10[1] = ppppplVar14;
            puVar10[2] = ppppplVar14;
            *(undefined2 *)(puVar10 + 3) = 0;
            uStack_e0 = 0;
            ppppplStack_138 = ppppplStack_168;
            uStack_130 = uStack_160;
            uStack_12c = uStack_15c;
            ppppplVar13 = (longlong *****)
                          func_0x00010002b020(&ppppplStack_178,&ppppplStack_138,puVar10);
          }
          if ((param_4[2] == (longlong ****)0x0) && (iVar25 == 0)) {
            puVar8 = &UNK_101996a79;
          }
          else {
            puVar8 = (undefined *)((longlong)param_4[1] + (longlong)iVar25);
          }
          free_idcv(ppppplVar13 + 5);
          *(undefined1 *)(ppppplVar13 + 5) = 7;
          ppppplStack_138 = ppppplVar13 + 6;
          *ppppplStack_138 = (longlong ****)0x0;
          ppppplVar13[7] = (longlong ****)0x0;
          ppppplVar13[8] = (longlong ****)0x0;
          FUN_10002b4d0(ppppplStack_138,puVar8,1);
          iVar25 = iVar25 + 1;
          param_4 = ppppplStack_d8;
        } while( true );
      }
      func_0x0001003b4090(0x620);
      FUN_10023f2d0(&ppppplStack_178,&ppppplStack_178,ppppplStack_178[1]);
      func_0x0001015ef9d4(ppppplStack_178,0x48);
    }
  }
  else {
    qsnprintf(auStack_70,0x20,&UNK_10198f768,ppppplStack_148);
    set_idcv_attr(param_1,auStack_70,param_4,0);
  }
code_r0x000100348668:
  FUN_1015efaf0(uStack_50 ^ (ulonglong)auStack_198);
  return;
code_r0x000100348694:
  FUN_10002b360();
code_r0x00010034869a:
  FUN_10002b360();
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

