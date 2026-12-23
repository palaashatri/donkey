// requested: print_strlit_type
// resolved: print_strlit_type @ 10002d600


undefined8 print_strlit_type(longlong *param_1,uint param_2,longlong param_3,uint param_4)

{
  code *pcVar1;
  ulonglong uVar2;
  char cVar3;
  char cVar4;
  undefined4 uVar5;
  uint uVar6;
  longlong *plVar7;
  longlong lVar8;
  longlong lVar9;
  char *pcVar10;
  char *pcVar11;
  ulonglong uVar12;
  undefined8 uVar13;
  uint uVar14;
  longlong *plVar15;
  byte bVar16;
  char cVar17;
  longlong lVar18;
  char *pcStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  char *pcStack_50;
  ulonglong uStack_48;
  ulonglong uStack_40;
  
                    /* 0x2d600  1318  print_strlit_type */
  pcStack_68 = (char *)0x0;
  uStack_60 = 0;
  uStack_58 = 0;
  bVar16 = (byte)param_2;
  cVar3 = (char)(param_2 >> 0x18);
  if (param_4 == 0xb) {
code_r0x00010002db25:
    if (((int)param_2 >> 0x18 & 0xffU) == 0xff) {
      pcVar10 = "<no conversion>";
code_r0x00010002db7e:
      if (param_4 != 0xb) {
        FUN_10002b590(&pcStack_68,&UNK_10198c1cc,pcVar10);
        goto code_r0x00010002db9b;
      }
    }
    else {
      if (cVar3 != '\0') {
        pcVar11 = (char *)get_encoding_name();
        if (pcVar11 == (char *)0x0) {
          pcVar10 = "<bad>";
        }
        else {
          pcVar10 = "<deleted>";
          if (*pcVar11 != '\0') {
            pcVar10 = pcVar11;
          }
        }
        goto code_r0x00010002db7e;
      }
      if (param_4 != 0xb) goto code_r0x00010002db9b;
      if ((param_2 & 3) == 1) {
        uVar13 = 2;
      }
      else {
        uVar13 = 1;
        if ((param_2 & 3) == 2) {
          uVar13 = 4;
        }
      }
      uVar5 = get_default_encoding_idx(uVar13);
      pcVar10 = (char *)get_encoding_name(uVar5);
      if ((pcVar10 == (char *)0x0) || (*pcVar10 == '\0')) {
        if (under_debugger == '\0') {
          interr(0x99a);
          pcVar1 = (code *)swi(3);
          uVar13 = (*pcVar1)();
          return uVar13;
        }
        pcVar1 = (code *)swi(3);
        uVar13 = (*pcVar1)();
        return uVar13;
      }
    }
    lVar9 = func_0x0001015f0e20(pcVar10);
    if (lVar9 == 0) {
      uStack_60 = 0;
    }
    else {
      uVar12 = lVar9 + 1;
      if (uStack_58 < uVar12) {
        pcStack_68 = (char *)qvector_reserve(&pcStack_68,pcStack_68,uVar12,1);
      }
      uStack_60 = uVar12;
      func_0x0001015f0dc6(pcStack_68,pcVar10,lVar9);
      pcStack_68[lVar9] = '\0';
    }
  }
  else {
    plVar15 = (longlong *)0x0;
    plVar7 = (longlong *)&UNK_10198ba40;
    uVar12 = 0;
    do {
      if (plVar15 != (longlong *)0x0) goto code_r0x00010002d6e9;
      if ((*(byte *)(plVar7 + 4) == bVar16) && (plVar15 = plVar7, plVar7 != (longlong *)0x0)) break;
      if (((((*(byte *)(plVar7 + 9) == bVar16) && (plVar15 = plVar7 + 5, plVar15 != (longlong *)0x0)
            ) || ((*(byte *)(plVar7 + 0xe) == bVar16 &&
                  (plVar15 = plVar7 + 10, plVar15 != (longlong *)0x0)))) ||
          ((*(byte *)(plVar7 + 0x13) == bVar16 &&
           (plVar15 = plVar7 + 0xf, plVar15 != (longlong *)0x0)))) ||
         ((*(byte *)(plVar7 + 0x18) == bVar16 &&
          (plVar15 = plVar7 + 0x14, plVar15 != (longlong *)0x0)))) goto code_r0x00010002d6e9;
      if (*(byte *)(plVar7 + 0x1d) == bVar16) {
        plVar15 = plVar7 + 0x19;
      }
      uVar12 = uVar12 + 0xf0;
      plVar7 = plVar7 + 0x1e;
    } while (uVar12 < 0x1e0);
    if (plVar15 == (longlong *)0x0) {
      return 0;
    }
code_r0x00010002d6e9:
    if (param_3 != 0) {
      lVar9 = plVar15[2];
      if ((lVar9 == 0) || (lVar8 = func_0x0001015f0e20(lVar9), lVar8 == 0)) {
        *(undefined8 *)(param_3 + 8) = 0;
      }
      else {
        FUN_10002b4d0(param_3,lVar9,lVar8);
      }
    }
    if (param_4 == 0x10) {
      lVar9 = plVar15[3];
      if ((lVar9 == 0) || (lVar8 = func_0x0001015f0e20(lVar9), lVar8 == 0)) {
        uStack_60 = 0;
      }
      else {
        uVar12 = lVar8 + 1;
        if (uStack_58 < uVar12) {
          pcStack_68 = (char *)qvector_reserve(&pcStack_68,pcStack_68,uVar12,1);
        }
        uStack_60 = uVar12;
        func_0x0001015f0dc6(pcStack_68,lVar9,lVar8);
        pcStack_68[lVar8] = '\0';
      }
    }
    if (bVar16 < 4) {
      cVar4 = (char)(param_2 >> 8);
      if (cVar4 == '\0') goto code_r0x00010002d854;
      cVar17 = (char)(param_2 >> 0x10);
      if (param_4 == 0x10) {
        FUN_10002b590(&pcStack_68,&UNK_10198c190,cVar4,(int)param_2 >> 0x10 & 0xff);
      }
      else if ((cVar4 == '$') && (cVar17 == '\0')) {
        if (uStack_58 < 4) {
          pcStack_68 = (char *)qvector_reserve(&pcStack_68,pcStack_68,4,1);
        }
        uStack_60 = 4;
        func_0x0001015f0dc6(pcStack_68,&UNK_10198c170,3);
        pcStack_68[3] = '\0';
      }
      else {
        FUN_10002cc20(&pcStack_68,&UNK_10198c178,*plVar15,cVar4);
        if (cVar17 != '\0') {
          FUN_10002b590(&pcStack_68,&UNK_10198c188,(int)param_2 >> 0x10 & 0xff);
        }
      }
    }
    else {
code_r0x00010002d854:
      if (param_4 != 0x10) {
        uVar14 = param_4 & 3;
        if (((param_4 & 3) == 0) || ((uVar14 != 1 && (uVar14 != 2)))) {
          lVar9 = *plVar15;
          if ((lVar9 == 0) || (lVar8 = func_0x0001015f0e20(lVar9), lVar8 == 0)) {
            uStack_60 = 0;
          }
          else {
            uVar12 = lVar8 + 1;
            if (uStack_58 < uVar12) {
              pcStack_68 = (char *)qvector_reserve(&pcStack_68,pcStack_68,uVar12,1);
            }
            uStack_60 = uVar12;
            func_0x0001015f0dc6(pcStack_68,lVar9,lVar8);
            pcStack_68[lVar8] = '\0';
          }
        }
        else {
          lVar9 = plVar15[1];
          if ((lVar9 == 0) || (lVar8 = func_0x0001015f0e20(lVar9), lVar8 == 0)) {
            uStack_60 = 0;
          }
          else {
            uVar12 = lVar8 + 1;
            if (uStack_58 < uVar12) {
              pcStack_68 = (char *)qvector_reserve(&pcStack_68,pcStack_68,uVar12,1);
            }
            uStack_60 = uVar12;
            func_0x0001015f0dc6(pcStack_68,lVar9,lVar8);
            pcStack_68[lVar8] = '\0';
          }
          if ((uVar14 == 2) && (3 < bVar16)) {
            qstrlwr(pcStack_68);
          }
        }
      }
    }
    if ((param_4 & 4) == 0) {
      pcStack_50 = (char *)0x0;
      uStack_48 = 0;
      uStack_40 = 0;
      pcVar11 = "";
      if (uStack_60 != 0) {
        pcVar11 = pcStack_68;
      }
      lVar9 = func_0x0001015f0da8(pcVar11,&UNK_10198c1a0);
      if (lVar9 != 0) {
        pcVar10 = pcVar11;
        do {
          lVar8 = lVar9 - (longlong)pcVar10;
          if (lVar8 != 0) {
            lVar18 = uStack_48 - 1;
            if (uStack_48 == 0) {
              lVar18 = 0;
            }
            uVar12 = lVar18 + 1 + lVar8;
            if (uStack_40 < uVar12) {
              pcStack_50 = (char *)qvector_reserve(&pcStack_50,pcStack_50,uVar12,1);
            }
            pcStack_50[lVar8 + lVar18] = '\0';
            uStack_48 = uVar12;
            func_0x0001015f0dc6(pcStack_50 + lVar18,pcVar10,lVar8);
          }
          lVar8 = uStack_48 - 1;
          if (uStack_48 == 0) {
            lVar8 = 0;
          }
          uVar12 = lVar8 + 1;
          if (uStack_40 < uVar12) {
            pcStack_50 = (char *)qvector_reserve(&pcStack_50,pcStack_50,uVar12,1);
          }
          pcStack_50[lVar8] = '\0';
          pcVar10 = (char *)(lVar9 + 1);
          uStack_48 = uVar12;
          lVar9 = func_0x0001015f0da8(pcVar10,&UNK_10198c1a0);
        } while (lVar9 != 0);
        if (pcVar10 != pcVar11) {
          if (*pcVar10 != '\0') {
            lVar8 = func_0x0001015f0e20(pcVar10);
            lVar9 = uStack_48 - 1;
            if (uStack_48 == 0) {
              lVar9 = 0;
            }
            uVar12 = lVar8 + 1 + lVar9;
            if (uStack_40 < uVar12) {
              pcStack_50 = (char *)qvector_reserve(&pcStack_50,pcStack_50,uVar12,1);
            }
            pcStack_50[lVar8 + lVar9] = '\0';
            uStack_48 = uVar12;
            func_0x0001015f0dc6(pcStack_50 + lVar9,pcVar10,lVar8);
          }
          uVar2 = uStack_58;
          uVar12 = uStack_60;
          pcVar11 = pcStack_68;
          pcStack_68 = pcStack_50;
          uStack_60 = uStack_48;
          uStack_58 = uStack_40;
          pcStack_50 = pcVar11;
          uStack_48 = uVar12;
          uStack_40 = uVar2;
          if (pcVar11 != (char *)0x0) {
            uStack_48 = 0;
            func_0x0001003afc60();
          }
          goto code_r0x00010002db1a;
        }
      }
      if (pcStack_50 != (char *)0x0) {
        uStack_48 = 0;
        func_0x0001003afc60();
      }
    }
code_r0x00010002db1a:
    if ((param_4 & 8) != 0) goto code_r0x00010002db25;
code_r0x00010002db9b:
    if (param_4 == 0x10) {
      uVar14 = (int)param_2 >> 0x18 & 0xff;
      if (uVar14 == 0xff) {
        lVar9 = uStack_60 - 1;
        if (uStack_60 == 0) {
          lVar9 = 0;
        }
        uVar12 = lVar9 + 0x11;
        if (uStack_58 < uVar12) {
          pcStack_68 = (char *)qvector_reserve(&pcStack_68,pcStack_68,uVar12,1);
        }
        pcStack_68[lVar9 + 0x10] = '\0';
        uStack_60 = uVar12;
        func_0x0001015f0dc6(pcStack_68 + lVar9,&UNK_10198c1d8,0x10);
      }
      else {
        if (cVar3 == '\0') {
          if ((param_2 & 3) == 1) {
            uVar6 = get_default_encoding_idx(2);
          }
          else {
            uVar13 = 1;
            if ((param_2 & 3) == 2) {
              uVar13 = 4;
            }
            uVar6 = get_default_encoding_idx(uVar13);
          }
        }
        else {
          uVar6 = uVar14;
        }
        pcVar11 = (char *)get_encoding_name(uVar6);
        if ((pcVar11 == (char *)0x0) || (*pcVar11 == '\0')) {
          FUN_10002b590(&pcStack_68,&UNK_10198c188,uVar14);
        }
        else {
          FUN_10002b590(&pcStack_68,&UNK_10198c1ec,pcVar11);
        }
      }
    }
  }
  pcVar11 = (char *)*param_1;
  lVar9 = param_1[2];
  *param_1 = (longlong)pcStack_68;
  param_1[1] = uStack_60;
  param_1[2] = uStack_58;
  if (pcVar11 != (char *)0x0) {
    uStack_60 = 0;
    pcStack_68 = pcVar11;
    uStack_58 = lVar9;
    func_0x0001003afc60();
  }
  return 1;
}

