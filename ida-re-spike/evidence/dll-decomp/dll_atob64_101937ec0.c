// requested: atob64
// resolved: atob64 @ 101937ec0


/* WARNING: Type propagation algorithm not settling */

undefined8 atob64(longlong *param_1,char *param_2)

{
  bool bVar1;
  int iVar2;
  uint uVar3;
  undefined *puVar4;
  longlong lVar5;
  char cVar6;
  char *pcVar7;
  bool bVar8;
  
                    /* 0x1937ec0  65  atob64 */
  bVar1 = false;
  while ((-1 < *param_2 && (iVar2 = isspace(*param_2), iVar2 != 0))) {
    param_2 = param_2 + 1;
  }
  if (*param_2 == '-') {
    bVar1 = true;
    do {
      pcVar7 = param_2 + 1;
      param_2 = param_2 + 1;
      if (*pcVar7 < '\0') break;
      iVar2 = isspace(*pcVar7);
    } while (iVar2 != 0);
  }
  lVar5 = lRam0000000101fddb40;
  cVar6 = *param_2;
joined_r0x000101937f36:
  if (0x4e < (int)cVar6 - 0x23U) {
    return 0;
  }
                    /* WARNING: Could not find normalized switch variable to match jumptable */
  switch((&UNK_1019383c0)[(int)((int)cVar6 - 0x23U)]) {
  case 0:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x3000) == 0x1000) goto code_r0x000101937fcd;
    cVar6 = param_2[1];
    param_2 = param_2 + 1;
    goto joined_r0x000101937f36;
  case 1:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe00) != 0x800) {
      return 0;
    }
    param_2 = param_2 + 1;
    puVar4 = &UNK_10198f5cc;
    goto code_r0x000101938227;
  case 2:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe0000) != 0x40000) {
      return 0;
    }
    lVar5 = 0;
    while( true ) {
      param_2 = param_2 + 1;
      if (1 < (byte)(*param_2 - 0x30U)) break;
      lVar5 = (ulonglong)(*param_2 == '1') + lVar5 * 2;
    }
    break;
  default:
    goto code_r0x000101937f79;
  case 0xb:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x3000) != 0x3000) {
      return 0;
    }
code_r0x000101937fcd:
    param_2 = param_2 + 1;
    puVar4 = &UNK_10198f768;
    goto code_r0x000101938227;
  case 0xd:
    if (param_2[1] == 'x') {
      bVar8 = (*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe00) == 0x600;
      goto code_r0x000101938019;
    }
    if (param_2[1] != 'b') {
      if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x1c000) != 0x4000) goto code_r0x000101938137;
      puVar4 = &UNK_101e26054;
      goto code_r0x000101938227;
    }
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe0000) != 0x60000) {
      return 0;
    }
    lVar5 = 0;
    for (param_2 = param_2 + 2; (byte)(*param_2 - 0x30U) < 2; param_2 = param_2 + 1) {
      lVar5 = (ulonglong)(*param_2 == '1') + lVar5 * 2;
    }
    break;
  case 0xe:
  case 0xf:
  case 0x10:
  case 0x11:
  case 0x12:
  case 0x13:
  case 0x14:
  case 0x15:
  case 0x16:
code_r0x000101938137:
    cVar6 = '0';
    pcVar7 = param_2;
    while ((-1 < *pcVar7 && (iVar2 = isxdigit(*pcVar7), iVar2 != 0))) {
      if (cVar6 < *pcVar7) {
        cVar6 = *pcVar7;
      }
      pcVar7 = pcVar7 + 1;
    }
    switch(*pcVar7) {
    case '.':
      goto code_r0x0001019381d7;
    default:
      iVar2 = toupper(pcVar7[-1]);
      if (iVar2 == 0x44) goto code_r0x0001019381fe;
      iVar2 = toupper(pcVar7[-1]);
      if ((iVar2 == 0x42) && ((*(uint *)(lVar5 + 0x410) & 0xe0000) == 0)) goto code_r0x000101938258;
      while ((-1 < *pcVar7 && (iVar2 = isspace(*pcVar7), iVar2 != 0))) {
        pcVar7 = pcVar7 + 1;
      }
      if (*pcVar7 != '\0') {
        return 0;
      }
      if ((*(uint *)(lVar5 + 0x410) & 0xe00) == 0x400) {
        puVar4 = &UNK_10198f5cc;
        goto code_r0x000101938227;
      }
      if ((*(uint *)(lVar5 + 0x410) & 0x1c000) == 0x8000) goto code_r0x0001019381c5;
      goto code_r0x000101938214;
    case 'B':
    case 'b':
code_r0x000101938258:
      if ((*(uint *)(lVar5 + 0x410) & 0xe0000) != 0) {
        return 0;
      }
      if ('1' < cVar6) {
        return 0;
      }
      lVar5 = 0;
      for (; (byte)(*param_2 - 0x30U) < 2; param_2 = param_2 + 1) {
        lVar5 = (ulonglong)(*param_2 == '1') + lVar5 * 2;
      }
      break;
    case 'D':
    case 'd':
      goto code_r0x0001019381fe;
    case 'H':
    case 'h':
      if ((*(uint *)(lVar5 + 0x410) & 0xe00) != 0) {
        return 0;
      }
      puVar4 = &UNK_10198f5cc;
      goto code_r0x000101938227;
    case 'O':
    case 'o':
      bVar8 = (*(uint *)(lVar5 + 0x410) & 0x1c000) == 0;
      goto code_r0x0001019381bf;
    case 'Q':
    case 'q':
      bVar8 = (*(uint *)(lVar5 + 0x410) & 0x1c000) == 0x14000;
code_r0x0001019381bf:
      if (!bVar8) {
        return 0;
      }
code_r0x0001019381c5:
      if ('7' < cVar6) {
        return 0;
      }
      puVar4 = &UNK_101e26054;
      goto code_r0x000101938227;
    }
  case 0x1d:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x1c000) != 0xc000) {
      return 0;
    }
    param_2 = param_2 + 1;
    puVar4 = &UNK_101e26054;
    goto code_r0x000101938227;
  case 0x3b:
    iVar2 = toupper(param_2[1]);
    if ((iVar2 != 0x42) || ((*(uint *)(lVar5 + 0x410) & 0xe0000) != 0x20000))
    goto code_r0x000101938374;
    lVar5 = 0;
    for (param_2 = param_2 + 2; (byte)(*param_2 - 0x30U) < 2; param_2 = param_2 + 1) {
      lVar5 = (ulonglong)(*param_2 == '1') + lVar5 * 2;
    }
    break;
  case 0x3f:
    uVar3 = *(uint *)(lRam0000000101fddb40 + 0x410) & 0xe0000;
    if ((uVar3 != 0x80000) && (uVar3 != 0xa0000)) {
      return 0;
    }
    if (param_2[1] != '\'') {
      return 0;
    }
    lVar5 = 0;
    for (param_2 = param_2 + 2; (byte)(*param_2 - 0x30U) < 2; param_2 = param_2 + 1) {
      lVar5 = (ulonglong)(*param_2 == '1') + lVar5 * 2;
    }
    break;
  case 0x45:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe00) != 0x200) {
      return 0;
    }
    bVar8 = param_2[1] == '\'';
code_r0x000101938019:
    if (!bVar8) {
      return 0;
    }
    param_2 = param_2 + 2;
    puVar4 = &UNK_10198f5cc;
    goto code_r0x000101938227;
  case 0x4c:
    bVar8 = (*(uint *)(lRam0000000101fddb40 + 0x410) & 0x1c000) == 0x10000;
    goto code_r0x000101938051;
  case 0x4e:
    bVar8 = (*(uint *)(lRam0000000101fddb40 + 0x410) & 0x1c000) == 0x1c000;
code_r0x000101938051:
    if (!bVar8) {
      return 0;
    }
    if (param_2[1] != '\'') {
      return 0;
    }
    param_2 = param_2 + 2;
    puVar4 = &UNK_101e26054;
    goto code_r0x000101938227;
  }
  *param_1 = lVar5;
code_r0x000101938374:
  if (bVar1) {
    *param_1 = -*param_1;
  }
  return 1;
code_r0x0001019381d7:
  if ((*(uint *)(lVar5 + 0x410) & 0x3000) != 0x2000) {
    return 0;
  }
code_r0x0001019381fe:
  if ((*(uint *)(lVar5 + 0x410) & 0x3000) == 0x1000) {
code_r0x000101937f79:
    return 0;
  }
code_r0x000101938214:
  if ('9' < cVar6) {
    return 0;
  }
  puVar4 = &UNK_10198f768;
code_r0x000101938227:
  iVar2 = qsscanf(param_2,puVar4,param_1);
  if (iVar2 != 1) {
    return 0;
  }
  goto code_r0x000101938374;
}

