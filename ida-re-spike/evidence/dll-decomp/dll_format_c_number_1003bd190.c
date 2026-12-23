// requested: format_c_number
// resolved: format_c_number @ 1003bd190


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void format_c_number(char *param_1,longlong param_2,ulonglong *param_3,int param_4,uint param_5)

{
  char *pcVar1;
  ulonglong uVar2;
  code *pcVar3;
  byte bVar4;
  char cVar5;
  uint uVar6;
  char *pcVar7;
  char *pcVar8;
  ulonglong uVar9;
  longlong lVar10;
  char *pcVar11;
  ulonglong uVar12;
  ulonglong uVar13;
  int iVar14;
  undefined *puVar15;
  int iVar16;
  undefined1 auStack_c8 [32];
  ulonglong uStack_a8;
  char acStack_98 [16];
  char *pcStack_88;
  longlong lStack_80;
  undefined8 uStack_78;
  char *pcStack_68;
  char acStack_60 [8];
  ulonglong uStack_58;
  
                    /* 0x3bd190  486  format_c_number */
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_c8;
  pcVar1 = param_1 + param_2;
  bVar4 = (byte)param_5;
  if (((param_4 < 9) || (param_3[1] != 0)) || (((param_5 & 8) == 0 && ((longlong)*param_3 < 0)))) {
    uVar12 = *param_3;
    if (param_4 < 9) goto code_r0x0001003bd204;
    uStack_a8 = uVar12;
    iVar16 = qsnprintf(param_1,param_2,&UNK_1019c85e0,param_3[1]);
    pcVar11 = param_1 + iVar16;
code_r0x0001003bd637:
    if ((param_5 & 8) != 0) {
      if (pcVar1 <= pcVar11) goto code_r0x0001003bd6d8;
      pcVar8 = "u";
      for (; pcVar11 != pcVar1 + -1; pcVar11 = pcVar11 + 1) {
        cVar5 = *pcVar8;
        pcVar8 = pcVar8 + 1;
        *pcVar11 = cVar5;
        if (cVar5 == '\0') goto code_r0x0001003bd678;
      }
      *pcVar11 = '\0';
    }
code_r0x0001003bd678:
    if (param_4 < 8) goto code_r0x0001003bd6b0;
    if (pcVar1 <= pcVar11) {
code_r0x0001003bd6d8:
      if (under_debugger == '\0') {
        interr(0x208);
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
    pcVar8 = "LL";
    for (; pcVar11 != pcVar1 + -1; pcVar11 = pcVar11 + 1) {
      cVar5 = *pcVar8;
      pcVar8 = pcVar8 + 1;
      *pcVar11 = cVar5;
      if (cVar5 == '\0') goto code_r0x0001003bd6b0;
    }
  }
  else {
    param_4 = 8;
    uVar12 = *param_3;
code_r0x0001003bd204:
    iVar16 = param_4 * 8;
    uVar9 = 1L << ((char)iVar16 - 1U & 0x3f);
    pcVar11 = param_1;
    uVar13 = uVar12;
    if ((((param_5 & 0x20) != 0) && ((uVar9 & uVar12) != 0)) && (uVar12 != uVar9)) {
      uVar13 = -uVar12;
      if (pcVar1 <= param_1) goto code_r0x0001003bd6fb;
      *param_1 = '-';
      pcVar11 = param_1 + 1;
      if (pcVar1 <= pcVar11) {
        pcVar11 = pcVar1 + -1;
        *pcVar11 = '\0';
      }
    }
    uVar2 = uVar9 * 2 - 1;
    uVar13 = uVar13 & uVar2;
    if ((((uVar9 & uVar13) != 0) && (uVar13 != uVar9)) && ((bVar4 & 0x4f) == 0x40)) {
      uVar13 = uVar13 | ~uVar2;
    }
    iVar14 = 0;
    uVar6 = param_5 & 7;
    if (uVar6 == 0) {
code_r0x0001003bd5e4:
      puVar15 = &UNK_10199cdf0;
      if ((param_5 & 8) != 0) {
        puVar15 = &UNK_10198f768;
      }
code_r0x0001003bd5fa:
      lVar10 = (longlong)pcVar1 - (longlong)pcVar11;
      if (iVar14 == 0) {
code_r0x0001003bd59b:
        iVar16 = qsnprintf(pcVar11,lVar10,puVar15,uVar13);
        pcVar11 = pcVar11 + iVar16;
      }
      else {
        uStack_a8 = uVar13;
        iVar16 = qsnprintf(pcVar11,lVar10,puVar15,iVar14);
        pcVar11 = pcVar11 + iVar16;
      }
      goto code_r0x0001003bd637;
    }
    if (uVar6 == 1) {
code_r0x0001003bd5b1:
      if (((param_3[1] == 0) && (*param_3 < 10)) && (-1 < (char)bVar4)) goto code_r0x0001003bd5e4;
      if ((param_5 & 0x10) != 0) {
        iVar14 = param_4 * 2;
      }
      puVar15 = &UNK_1019c85b0;
      if ((param_5 & 0x10) == 0) {
        puVar15 = &UNK_1019aaf48;
      }
      goto code_r0x0001003bd5fa;
    }
    if (uVar6 == 2) {
      if (((param_3[1] == 0) && (*param_3 < 8)) && (-1 < (char)bVar4)) goto code_r0x0001003bd5e4;
      if ((param_5 & 0x10) != 0) {
        puVar15 = &UNK_1019c85c0;
        iVar14 = *(int *)(&UNK_1019c84a8 + (longlong)param_4 * 8);
        goto code_r0x0001003bd5fa;
      }
      puVar15 = &UNK_1019c85cc;
      lVar10 = (longlong)pcVar1 - (longlong)pcVar11;
      goto code_r0x0001003bd59b;
    }
    if (uVar6 != 3) {
      if (uVar6 != 4) goto code_r0x0001003bd5b1;
      if (pcVar1 <= pcVar11) goto code_r0x0001003bd6d8;
      pcVar7 = "0b";
      pcVar8 = pcVar1 + -1;
      for (; pcVar11 != pcVar8; pcVar11 = pcVar11 + 1) {
        cVar5 = *pcVar7;
        pcVar7 = pcVar7 + 1;
        *pcVar11 = cVar5;
        if (cVar5 == '\0') goto code_r0x0001003bd2d8;
      }
      *pcVar11 = '\0';
code_r0x0001003bd2d8:
      bVar4 = (byte)(param_5 >> 4) & 1;
      if (0 < iVar16) {
        do {
          if ((bVar4 != 0) || ((uVar13 & uVar9) != 0)) {
            if (pcVar1 <= pcVar11) goto code_r0x0001003bd6fb;
            *pcVar11 = ((uVar9 & uVar13) != 0) + '0';
            pcVar11 = pcVar11 + 1;
            if (pcVar1 <= pcVar11) {
              *pcVar8 = '\0';
              pcVar11 = pcVar8;
            }
            bVar4 = 1;
          }
          iVar14 = iVar14 + 1;
          uVar9 = uVar9 >> 1;
        } while (iVar14 < iVar16);
      }
      if (bVar4 == 0) {
        if (pcVar1 <= pcVar11) {
code_r0x0001003bd6fb:
          if (under_debugger == '\0') {
            interr(0x206);
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        *pcVar11 = '0';
        pcVar11 = pcVar11 + 1;
        if (pcVar1 <= pcVar11) {
          pcVar11 = pcVar1 + -1;
          *pcVar11 = '\0';
          goto code_r0x0001003bd340;
        }
      }
      else {
code_r0x0001003bd340:
        if (pcVar1 <= pcVar11) {
          if (under_debugger != '\0') {
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          interr(0x207);
code_r0x0001003bd725:
          if (under_debugger != '\0') {
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          interr(0x208);
code_r0x0001003bd73a:
          if (under_debugger == (char)iVar14) {
            interr(0x208);
            pcVar3 = (code *)swi(3);
            (*pcVar3)();
            return;
          }
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
      }
      *pcVar11 = '\0';
      goto code_r0x0001003bd637;
    }
    acStack_98[0] = (char)uVar12;
    if ((acStack_98[0] == '\0') || (acStack_98[0] == '\'')) {
      if (pcVar1 <= pcVar11) {
        if (under_debugger == '\0') {
          interr(0x208);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      pcVar8 = "\'\\\'\'";
      if (acStack_98[0] == '\0') {
        pcVar8 = "\'\\0\'";
      }
      for (; pcVar11 != pcVar1 + -1; pcVar11 = pcVar11 + 1) {
        cVar5 = *pcVar8;
        pcVar8 = pcVar8 + 1;
        *pcVar11 = cVar5;
        if (cVar5 == '\0') goto code_r0x0001003bd6b0;
      }
      *pcVar11 = '\0';
      goto code_r0x0001003bd6b0;
    }
    if (pcVar1 <= pcVar11) goto code_r0x0001003bd756;
    *pcVar11 = '\'';
    pcVar11 = pcVar11 + 1;
    if (pcVar1 <= pcVar11) {
      pcVar11 = pcVar1 + -1;
      *pcVar11 = '\0';
    }
    if ((param_5 >> 8 & 1) == 0) {
      pcStack_88 = (char *)0x0;
      lStack_80 = 0;
      uStack_78 = 0;
      cVar5 = idb_utf8(&pcStack_88,acStack_98,1);
      if (cVar5 == '\0') {
        iVar16 = qsnprintf(pcVar11,(longlong)pcVar1 - (longlong)pcVar11,&UNK_10198c244,acStack_98[0]
                          );
        pcVar11 = pcVar11 + iVar16;
      }
      else {
        if (pcVar1 <= pcVar11) goto code_r0x0001003bd725;
        pcVar8 = "";
        if (lStack_80 != 0) {
          pcVar8 = pcStack_88;
        }
        for (; pcVar11 != pcVar1 + -1; pcVar11 = pcVar11 + 1) {
          cVar5 = *pcVar8;
          pcVar8 = pcVar8 + 1;
          *pcVar11 = cVar5;
          if (cVar5 == '\0') goto code_r0x0001003bd430;
        }
        *pcVar11 = '\0';
      }
code_r0x0001003bd430:
      if (pcStack_88 != (char *)0x0) {
        lStack_80 = 0;
        func_0x0001003afc60(pcStack_88);
      }
    }
    else {
      pcVar8 = acStack_60;
      iVar16 = (int)uVar13;
      uVar12 = uVar13 & 0xffffffff;
      while (iVar16 != 0) {
        *pcVar8 = (char)uVar12;
        pcVar8 = pcVar8 + 1;
        iVar16 = (int)(uVar12 >> 8);
        uVar12 = uVar12 >> 8;
      }
      *pcVar8 = '\0';
      func_0x0001003afe80(acStack_60,(longlong)pcVar8 - (longlong)acStack_60);
      pcStack_68 = acStack_60;
      iVar16 = get_utf8_char(&pcStack_68);
      if (iVar16 == -1) {
        pcStack_88 = (char *)(uVar13 & 0xffffffff);
        lStack_80 = 0;
        uStack_a8 = CONCAT44(uStack_a8._4_4_,0x81);
        format_c_number(param_1,param_2,&pcStack_88,4);
        goto code_r0x0001003bd6b0;
      }
      if (pcVar1 <= pcVar11) goto code_r0x0001003bd73a;
      pcVar8 = acStack_60;
      for (; pcVar11 != pcVar1 + -1; pcVar11 = pcVar11 + 1) {
        cVar5 = *pcVar8;
        pcVar8 = pcVar8 + 1;
        *pcVar11 = cVar5;
        if (cVar5 == '\0') goto code_r0x0001003bd4eb;
      }
      *pcVar11 = '\0';
    }
code_r0x0001003bd4eb:
    if (pcVar1 <= pcVar11) {
code_r0x0001003bd756:
      if (under_debugger == '\0') {
        interr(0x206);
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
    *pcVar11 = '\'';
    pcVar11 = pcVar11 + 1;
    if (pcVar1 <= pcVar11) {
      pcVar11 = pcVar1 + -1;
      *pcVar11 = '\0';
      if (pcVar1 <= pcVar11) {
        if (under_debugger == '\0') {
          interr(0x207);
          pcVar3 = (code *)swi(3);
          (*pcVar3)();
          return;
        }
        pcVar3 = (code *)swi(3);
        (*pcVar3)();
        return;
      }
    }
  }
  *pcVar11 = '\0';
code_r0x0001003bd6b0:
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_c8);
  return;
}

