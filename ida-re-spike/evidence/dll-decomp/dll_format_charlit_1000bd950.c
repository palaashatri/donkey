// requested: format_charlit
// resolved: format_charlit @ 1000bd950


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void format_charlit(longlong *param_1,longlong *param_2,undefined8 param_3,uint param_4,int param_5)

{
  longlong *plVar1;
  char cVar2;
  char cVar3;
  int iVar4;
  undefined8 uVar5;
  longlong lVar6;
  char cVar7;
  longlong lVar8;
  longlong lVar9;
  uint uVar10;
  int iVar11;
  ulonglong uVar12;
  byte bVar13;
  bool bVar14;
  undefined1 auStack_118 [32];
  undefined1 uStack_f8;
  uint uStack_e8;
  char cStack_e4;
  char *pcStack_e0;
  ulonglong uStack_d8;
  ulonglong uStack_d0;
  uint uStack_c8;
  longlong *plStack_c0;
  longlong lStack_b8;
  longlong *plStack_b0;
  undefined *puStack_a8;
  ulonglong uStack_a0;
  longlong lStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  longlong *aplStack_80 [6];
  undefined2 uStack_50;
  undefined1 uStack_4e;
  undefined1 uStack_4d;
  ulonglong uStack_48;
  
                    /* 0xbd950  488  format_charlit */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_118;
  pcStack_e0 = (char *)0x0;
  uStack_d8 = 0;
  uStack_d0 = 0;
  plStack_c0 = param_2;
  plStack_b0 = param_1;
  pcStack_e0 = (char *)qvector_reserve(&pcStack_e0,0,0x10,1);
  lVar9 = lRam0000000101fddb40;
  uStack_c8 = param_4 & 8;
  cStack_e4 = *(char *)(lRam0000000101fddb40 + 0x449);
  if (cStack_e4 == '\0') {
    if ((uStack_c8 != 0) && (cVar2 = getinf_flag(2), cVar2 == '\0')) goto code_r0x0001000bdf15;
    cStack_e4 = '\'';
  }
  lVar8 = *param_2;
  puStack_a8 = &UNK_101992ae8;
  uStack_88 = 0;
  uStack_a0 = 0;
  lStack_b8 = lVar8;
  lStack_98 = lVar8;
  uStack_90 = param_3;
  if (param_5 < 1) {
    param_5 = func_0x0001001d51e0(1);
code_r0x0001000bda41:
    bVar14 = true;
    uVar5 = func_0x0001001d5310(param_5);
    uStack_f8 = 0;
    FUN_1004252b0(aplStack_80,&puStack_a8,uVar5,0);
    iVar11 = 0;
    uVar12 = 0;
    while( true ) {
      cVar2 = (**(code **)(*aplStack_80[0] + 8))();
      if (cVar2 != '\0') break;
      iVar4 = FUN_100425440(aplStack_80,&uStack_50,&uStack_e8);
      bVar13 = (byte)param_4;
      if (iVar4 == 0) {
        if (uStack_e8 == 0) {
          bVar14 = iVar11 != 0;
          if (iVar11 != 0) {
            while (cVar2 = (**(code **)(*aplStack_80[0] + 8))(), cVar2 == '\0') {
              iVar4 = FUN_100425440(aplStack_80,&uStack_50,&uStack_e8);
              if ((iVar4 != 0) || (uStack_e8 != 0)) {
                *plStack_c0 = lVar8 + uVar12;
                goto code_r0x0001000bde8c;
              }
            }
          }
          goto code_r0x0001000bdc5b;
        }
        if ((uStack_e8 < 0x20) ||
           ((uStack_e8 < 0x100 &&
            (lVar6 = func_0x0001015f0dd2(*(undefined8 *)(lVar9 + 0x450)), lVar6 != 0)))) {
code_r0x0001000bdc10:
          bVar14 = (bool)(bVar13 & 1);
          if ((param_4 & 1) != 0) {
            if ((param_4 & 2) == 0) {
              uVar10 = uStack_e8;
code_r0x0001000bdc46:
              bVar14 = (bool)(bVar13 & 1);
              qsnprintf(&uStack_50,8,&UNK_10198c244,uVar10);
            }
            else {
              uStack_50 = (undefined2)_UNK_101995e6c;
              uStack_4e = (undefined1)((uint)_UNK_101995e6c >> 0x10);
              uStack_4d = 0;
              uStack_e8 = 0xfffd;
            }
          }
        }
        else if (uStack_e8 == 0xff) {
          bVar14 = (bool)(bVar13 & 1);
          if ((param_4 & 1) != 0) {
            if ((param_4 & 4) == 0) {
              if ((param_4 & 2) == 0) {
                uVar10 = 0xff;
                goto code_r0x0001000bdc46;
              }
              uStack_50 = (undefined2)_UNK_101995e6c;
              uStack_4e = (undefined1)((uint)_UNK_101995e6c >> 0x10);
              uStack_4d = 0;
              uStack_e8 = 0xfffd;
            }
            else {
              uStack_e8 = -(uint)((param_4 & 4) != 0) & 0xff;
              func_0x0001003b32a0(&uStack_50);
            }
          }
        }
        else if (((0x7f < uStack_e8) && ((*(byte *)(lVar9 + 0x410) & 0x80) != 0)) &&
                (cVar2 = getinf_flag(2), cVar2 == '\0')) goto code_r0x0001000bdc10;
code_r0x0001000bdc5b:
        if (bVar14 == false) break;
        if ((uStack_e8 != 0) && (cVar2 = is_cp_graphical(), cVar2 == '\0')) {
          if ((param_4 & 1) != 0) {
            if ((param_4 & 2) == 0) goto code_r0x0001000bdcaa;
            uStack_50 = (undefined2)_UNK_101995e6c;
            uStack_4e = (undefined1)((uint)_UNK_101995e6c >> 0x10);
            uStack_4d = 0;
            uStack_e8 = 0xfffd;
          }
          goto code_r0x0001000bdcbf;
        }
      }
      else {
        if (iVar4 == 2) {
          uStack_e8 = (uint)(byte)uStack_50;
        }
        else if (iVar4 == 1) {
          uStack_e8 = (uint)*(byte *)(uVar12 + lVar8);
        }
        if ((param_4 & 1) != 0) {
          if ((param_4 & 2) == 0) {
code_r0x0001000bdcaa:
            qsnprintf(&uStack_50,8,&UNK_10198c244,uStack_e8);
          }
          else {
            uStack_50 = (undefined2)_UNK_101995e6c;
            uStack_4e = (undefined1)((uint)_UNK_101995e6c >> 0x10);
            uStack_4d = 0;
            uStack_e8 = 0xfffd;
          }
        }
code_r0x0001000bdcbf:
        bVar14 = (bool)(bVar13 & 1);
        if ((param_4 & 1) == 0) break;
      }
      iVar11 = iVar11 + 1;
      lVar6 = func_0x0001015f0e20(&uStack_50);
      lVar8 = uStack_d8 - 1;
      if (uStack_d8 == 0) {
        lVar8 = 0;
      }
      uVar12 = lVar6 + 1 + lVar8;
      if (uStack_d0 < uVar12) {
        pcStack_e0 = (char *)qvector_reserve(&pcStack_e0,pcStack_e0,uVar12,1);
      }
      pcStack_e0[lVar6 + lVar8] = '\0';
      uStack_d8 = uVar12;
      if (lVar8 != 0) {
        func_0x0001015f0dc6(pcStack_e0 + lVar6,pcStack_e0,lVar8);
      }
      func_0x0001015f0dc6(pcStack_e0,&uStack_50,lVar6);
      lVar8 = lStack_b8;
      uVar12 = uStack_a0;
    }
    cVar2 = cStack_e4;
    *plStack_c0 = uVar12 + lVar8;
    if ((bVar14 != false) && (uStack_c8 != 0)) {
      cVar7 = cVar2;
      if (1 < uVar12) {
        cVar3 = getinf_flag(2);
        if ((cVar3 == '\0') && ((*(byte *)(lVar9 + 0x410) & 0x20) != 0)) goto code_r0x0001000bdf08;
        if ((*(byte *)(lVar9 + 0x410) & 8) != 0) {
          cVar7 = '\"';
        }
      }
      lVar8 = uStack_d8 - 1;
      if (uStack_d8 == 0) {
        lVar8 = 0;
      }
      uVar12 = lVar8 + 2;
      if (uStack_d0 < uVar12) {
        pcStack_e0 = (char *)qvector_reserve(&pcStack_e0,pcStack_e0,uVar12,1);
      }
      pcStack_e0[lVar8 + 1] = '\0';
      uStack_d8 = uVar12;
      if (lVar8 != 0) {
        func_0x0001015f0dc6(pcStack_e0 + 1,pcStack_e0,lVar8);
      }
      *pcStack_e0 = cVar7;
      if ((*(byte *)(lVar9 + 0x410) & 0x10) == 0) {
        lVar9 = uStack_d8 - 1;
        if (uStack_d8 == 0) {
          lVar9 = 0;
        }
        uVar12 = lVar9 + 2;
        if (uStack_d0 < uVar12) {
          pcStack_e0 = (char *)qvector_reserve(&pcStack_e0,pcStack_e0,uVar12,1);
        }
        pcStack_e0[lVar9] = cVar2;
        pcStack_e0[lVar9 + 1] = '\0';
        uStack_d8 = uVar12;
      }
    }
code_r0x0001000bde8c:
    plVar1 = plStack_b0;
    if (plStack_b0 != (longlong *)0x0) {
      lVar9 = uStack_d8 - 1;
      if (uStack_d8 == 0) {
        lVar9 = 0;
      }
      if (lVar9 != 0) {
        lVar8 = plStack_b0[1] + -1;
        if (plStack_b0[1] == 0) {
          lVar8 = 0;
        }
        uVar12 = lVar8 + lVar9 + 1;
        if ((ulonglong)plStack_b0[2] < uVar12) {
          lVar6 = qvector_reserve(plStack_b0,*plStack_b0,uVar12,1);
          *plVar1 = lVar6;
        }
        plVar1[1] = uVar12;
        *(undefined1 *)(lVar8 + lVar9 + *plVar1) = 0;
        func_0x0001015f0de4(*plVar1 + lVar8,pcStack_e0,lVar9);
      }
    }
  }
  else {
    iVar11 = get_encoding_bpu(param_5);
    if (iVar11 < 2) goto code_r0x0001000bda41;
  }
code_r0x0001000bdf08:
  puStack_a8 = &UNK_10198c130;
code_r0x0001000bdf15:
  if (pcStack_e0 != (char *)0x0) {
    uStack_d8 = 0;
    func_0x0001003afc60();
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_118);
  return;
}

