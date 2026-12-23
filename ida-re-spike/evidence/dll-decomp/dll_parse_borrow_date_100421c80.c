// requested: parse_borrow_date
// resolved: parse_borrow_date @ 100421c80


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void parse_borrow_date(longlong param_1,undefined1 *param_2)

{
  bool bVar1;
  int iVar2;
  longlong lVar3;
  undefined8 *puVar4;
  undefined *puVar5;
  undefined8 uVar6;
  bool bVar7;
  undefined1 *puVar8;
  undefined1 auStack_e8 [32];
  int *piStack_c8;
  int *piStack_c0;
  char acStack_b8 [4];
  int iStack_b4;
  int iStack_b0;
  int iStack_ac;
  int iStack_a8;
  undefined1 auStack_a4 [3];
  undefined1 uStack_a1;
  undefined4 auStack_a0 [2];
  longlong alStack_98 [3];
  undefined8 uStack_80;
  undefined4 uStack_78;
  int iStack_74;
  int iStack_70;
  int iStack_6c;
  undefined8 uStack_68;
  undefined4 uStack_60;
  undefined1 auStack_58 [32];
  ulonglong uStack_38;
  
                    /* 0x421c80  1267  parse_borrow_date */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_e8;
  bVar7 = false;
  auStack_a0[0] = 0;
  uStack_a1 = 0;
  piStack_c8 = &iStack_b0;
  iVar2 = qsscanf(param_2,&UNK_1019cd688,auStack_a0,acStack_b8);
  if (iVar2 == 2) {
    if ((param_2[iStack_b0] == '\0') && ((acStack_b8[0] == 'd' || (acStack_b8[0] == 'w')))) {
      _time64(0);
      goto code_r0x000100421ee0;
    }
code_r0x000100421ebf:
    if (param_1 == 0) goto code_r0x000100421ee0;
    uVar6 = 0x15;
    puVar5 = &UNK_1019cd6f0;
  }
  else {
    piStack_c0 = &iStack_b0;
    piStack_c8 = &iStack_ac;
    iVar2 = qsscanf(param_2,&UNK_1019cd690,&iStack_a8,auStack_a4);
    if (iVar2 == 3) {
      iStack_b4 = 0;
      do {
        iVar2 = _stricmp(auStack_a4,*(undefined8 *)(&UNK_1019cd600 + (longlong)iStack_b4 * 8));
        if (iVar2 == 0) break;
        iStack_b4 = iStack_b4 + 1;
      } while (iStack_b4 < 0xc);
      piStack_c0 = (int *)CONCAT44(piStack_c0._4_4_,iStack_a8);
      piStack_c8 = (int *)CONCAT44(piStack_c8._4_4_,iStack_b4 + 1);
      qsnprintf(auStack_58,0x20,&UNK_1019cd6a0,iStack_ac);
      puVar8 = auStack_58;
    }
    else {
      piStack_c0 = &iStack_b0;
      piStack_c8 = &iStack_a8;
      iVar2 = qsscanf(param_2,&UNK_1019cd6b0,&iStack_ac,&iStack_b4);
      iStack_b4 = iStack_b4 + -1;
      puVar8 = param_2;
      if (iVar2 != 3) goto code_r0x000100421ebf;
    }
    if (0xb < iStack_b4) goto code_r0x000100421ebf;
    if (param_2[iStack_b0] == '\0') {
      uStack_80 = 0;
      uStack_78 = 0;
      uStack_68 = 0;
      iStack_6c = iStack_ac + -0x76c;
      iStack_74 = iStack_a8;
      uStack_60 = 0xffffffff;
      iStack_70 = iStack_b4;
      lVar3 = _mktime64(&uStack_80);
      if (lVar3 == -1) {
code_r0x000100421e9b:
        bVar1 = false;
      }
      else {
        puVar4 = (undefined8 *)FUN_10041f970(alStack_98,lVar3);
        bVar7 = true;
        puVar5 = &UNK_10198c24b;
        if (puVar4[1] != 0) {
          puVar5 = (undefined *)*puVar4;
        }
        iVar2 = func_0x0001015f0e32(puVar5,puVar8);
        if (iVar2 != 0) goto code_r0x000100421e9b;
        bVar1 = true;
      }
      if ((bVar7) && (alStack_98[0] != 0)) {
        alStack_98[1] = 0;
        func_0x0001003afc60();
      }
      if (bVar1) goto code_r0x000100421ee0;
      goto code_r0x000100421ebf;
    }
    if (param_1 == 0) goto code_r0x000100421ee0;
    uVar6 = 0x2f;
    puVar5 = &UNK_1019cd6c0;
  }
  FUN_10002b4d0(param_1,puVar5,uVar6);
code_r0x000100421ee0:
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_e8);
  return;
}

