// requested: parse_timestamp
// resolved: parse_timestamp @ 10161d760


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void parse_timestamp(longlong *param_1,longlong param_2,ulonglong param_3)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined1 auStack_d8 [32];
  char *pcStack_b8;
  int *piStack_b0;
  undefined4 *puStack_a8;
  undefined4 *puStack_a0;
  int *piStack_98;
  char cStack_88;
  char acStack_87 [3];
  int iStack_84;
  int iStack_80;
  int iStack_7c;
  int iStack_78;
  undefined4 uStack_74;
  int iStack_70;
  int iStack_6c;
  undefined4 uStack_68;
  undefined4 uStack_64;
  undefined4 uStack_60;
  undefined4 uStack_5c;
  int iStack_58;
  undefined4 uStack_54;
  int iStack_50;
  int iStack_4c;
  undefined8 uStack_48;
  undefined4 uStack_40;
  ulonglong uStack_38;
  
                    /* 0x161d760  1284  parse_timestamp */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_d8;
  if ((param_2 == 0) || (iVar1 = func_0x0001015f0e32(param_2,&UNK_10198f648), iVar1 == 0)) {
    *param_1 = 0;
    goto code_r0x00010161d99f;
  }
  iStack_7c = 0;
  puVar5 = &UNK_101d65378;
  iStack_78 = 0;
  if ((param_3 & 2) == 0) {
    puVar5 = &UNK_101d65358;
  }
  uStack_74 = 0;
  piStack_98 = &iStack_80;
  iStack_6c = 0;
  puStack_a0 = &uStack_64;
  uStack_68 = 0;
  puStack_a8 = &uStack_68;
  uStack_64 = 0;
  piStack_b0 = &iStack_6c;
  iStack_80 = 0;
  pcStack_b8 = (char *)&uStack_74;
  iVar1 = qsscanf(param_2,puVar5,&iStack_7c,&iStack_78);
  if (iVar1 != 6) {
    piStack_b0 = &iStack_80;
    pcStack_b8 = (char *)&uStack_74;
    iVar1 = qsscanf(param_2,&UNK_101d65398,&iStack_7c,&iStack_78);
    if (iVar1 != 3) {
      piStack_b0 = &iStack_70;
      cStack_88 = '\0';
      pcStack_b8 = acStack_87;
      acStack_87[0] = '\0';
      iStack_84 = 0;
      iStack_70 = 0;
      iVar1 = qsscanf(param_2,&UNK_101d65348,&cStack_88,&iStack_84);
      if (((iVar1 != 3) || (lVar4 = func_0x0001015f0e20(param_2), iStack_70 != lVar4)) ||
         (((cStack_88 - 0x2bU & 0xfd) != 0 || (iStack_84 == 0)))) goto code_r0x00010161d99f;
      iVar1 = 1;
      if (acStack_87[0] == 'H') {
code_r0x00010161d8df:
        iVar1 = iVar1 * 0x3c;
code_r0x00010161d8e2:
        iVar1 = iVar1 * 0x3c;
      }
      else {
        if (acStack_87[0] == 'M') goto code_r0x00010161d8e2;
        if (acStack_87[0] != 'S') {
          if (acStack_87[0] != 'd') {
            if (acStack_87[0] != 'w') goto code_r0x00010161d99f;
            iVar1 = 7;
          }
          iVar1 = iVar1 * 0x18;
          goto code_r0x00010161d8df;
        }
      }
      iVar2 = _time64(0);
      iVar1 = iVar1 * iStack_84;
      if (cStack_88 != '+') {
        iVar1 = -iVar1;
      }
      *param_1 = (ulonglong)(uint)(iVar1 + iVar2) << 0x20;
      goto code_r0x00010161d99f;
    }
  }
  lVar4 = func_0x0001015f0e20(param_2);
  if ((iStack_80 == lVar4) ||
     ((((param_3 & 1) != 0 && (iStack_80 + 1 == lVar4)) && (*(char *)(iStack_80 + param_2) == 'Z')))
     ) {
    iStack_4c = iStack_7c + -0x76c;
    uStack_48 = 0;
    iStack_50 = iStack_78 + -1;
    uStack_40 = 0xffffffff;
    uStack_54 = uStack_74;
    iStack_58 = iStack_6c;
    uStack_5c = uStack_68;
    uStack_60 = uStack_64;
    if ((param_3 & 1) == 0) {
      uVar3 = _mktime64();
      *param_1 = (ulonglong)uVar3 << 0x20;
    }
    else {
      uVar3 = func_0x0001003af910(&uStack_60);
      *param_1 = (ulonglong)uVar3 << 0x20;
    }
  }
code_r0x00010161d99f:
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_d8);
  return;
}

