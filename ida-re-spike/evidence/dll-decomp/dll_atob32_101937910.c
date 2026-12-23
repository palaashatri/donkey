// requested: atob32
// resolved: atob32 @ 101937910


/* WARNING: Type propagation algorithm not settling */

undefined8 atob32(int *param_1,char *param_2)

{
  bool bVar1;
  longlong lVar2;
  int iVar3;
  uint uVar4;
  undefined *puVar5;
  char cVar6;
  char *pcVar7;
  bool bVar8;
  
                    /* 0x1937910  64  atob32 */
  bVar1 = false;
  while ((-1 < *param_2 && (iVar3 = isspace(*param_2), iVar3 != 0))) {
    param_2 = param_2 + 1;
  }
  if (*param_2 == '-') {
    bVar1 = true;
    do {
      pcVar7 = param_2 + 1;
      param_2 = param_2 + 1;
      if (*pcVar7 < '\0') break;
      iVar3 = isspace(*pcVar7);
    } while (iVar3 != 0);
  }
  lVar2 = lRam0000000101fddb40;
  cVar6 = *param_2;
joined_r0x000101937986:
  if (0x4e < (int)cVar6 - 0x23U) {
    return 0;
  }
                    /* WARNING: Could not find normalized switch variable to match jumptable */
  switch((&UNK_101937e0c)[(int)((int)cVar6 - 0x23U)]) {
  case 0:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x3000) == 0x1000) goto code_r0x000101937a1d;
    cVar6 = param_2[1];
    param_2 = param_2 + 1;
    goto joined_r0x000101937986;
  case 1:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe00) != 0x800) {
      return 0;
    }
    param_2 = param_2 + 1;
    puVar5 = &UNK_1019ae520;
    goto code_r0x000101937c77;
  case 2:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe0000) != 0x40000) {
      return 0;
    }
    iVar3 = 0;
    while( true ) {
      param_2 = param_2 + 1;
      if (1 < (byte)(*param_2 - 0x30U)) break;
      iVar3 = (uint)(*param_2 == '1') + iVar3 * 2;
    }
    break;
  default:
    goto code_r0x0001019379c9;
  case 0xb:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x3000) != 0x3000) {
      return 0;
    }
code_r0x000101937a1d:
    param_2 = param_2 + 1;
    puVar5 = &UNK_10198f87c;
    goto code_r0x000101937c77;
  case 0xd:
    if (param_2[1] == 'x') {
      bVar8 = (*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe00) == 0x600;
      goto code_r0x000101937a69;
    }
    if (param_2[1] != 'b') {
      if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x1c000) != 0x4000) goto code_r0x000101937b86;
      puVar5 = &UNK_1019e2798;
      goto code_r0x000101937c77;
    }
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe0000) != 0x60000) {
      return 0;
    }
    iVar3 = 0;
    for (param_2 = param_2 + 2; (byte)(*param_2 - 0x30U) < 2; param_2 = param_2 + 1) {
      iVar3 = (uint)(*param_2 == '1') + iVar3 * 2;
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
code_r0x000101937b86:
    cVar6 = '0';
    pcVar7 = param_2;
    while ((-1 < *pcVar7 && (iVar3 = isxdigit(*pcVar7), iVar3 != 0))) {
      if (cVar6 < *pcVar7) {
        cVar6 = *pcVar7;
      }
      pcVar7 = pcVar7 + 1;
    }
    switch(*pcVar7) {
    case '.':
      goto code_r0x000101937c27;
    default:
      iVar3 = toupper(pcVar7[-1]);
      if (iVar3 == 0x44) goto code_r0x000101937c4e;
      iVar3 = toupper(pcVar7[-1]);
      if ((iVar3 == 0x42) && ((*(uint *)(lVar2 + 0x410) & 0xe0000) == 0)) goto code_r0x000101937ca8;
      while ((-1 < *pcVar7 && (iVar3 = isspace(*pcVar7), iVar3 != 0))) {
        pcVar7 = pcVar7 + 1;
      }
      if (*pcVar7 != '\0') {
        return 0;
      }
      if ((*(uint *)(lVar2 + 0x410) & 0xe00) == 0x400) {
        puVar5 = &UNK_1019ae520;
        goto code_r0x000101937c77;
      }
      if ((*(uint *)(lVar2 + 0x410) & 0x1c000) == 0x8000) goto code_r0x000101937c15;
      goto code_r0x000101937c64;
    case 'B':
    case 'b':
code_r0x000101937ca8:
      if ((*(uint *)(lVar2 + 0x410) & 0xe0000) != 0) {
        return 0;
      }
      if ('1' < cVar6) {
        return 0;
      }
      iVar3 = 0;
      for (; (byte)(*param_2 - 0x30U) < 2; param_2 = param_2 + 1) {
        iVar3 = (uint)(*param_2 == '1') + iVar3 * 2;
      }
      break;
    case 'D':
    case 'd':
      goto code_r0x000101937c4e;
    case 'H':
    case 'h':
      if ((*(uint *)(lVar2 + 0x410) & 0xe00) != 0) {
        return 0;
      }
      puVar5 = &UNK_1019ae520;
      goto code_r0x000101937c77;
    case 'O':
    case 'o':
      bVar8 = (*(uint *)(lVar2 + 0x410) & 0x1c000) == 0;
      goto code_r0x000101937c0f;
    case 'Q':
    case 'q':
      bVar8 = (*(uint *)(lVar2 + 0x410) & 0x1c000) == 0x14000;
code_r0x000101937c0f:
      if (!bVar8) {
        return 0;
      }
code_r0x000101937c15:
      if ('7' < cVar6) {
        return 0;
      }
      puVar5 = &UNK_1019e2798;
      goto code_r0x000101937c77;
    }
  case 0x1d:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x1c000) != 0xc000) {
      return 0;
    }
    param_2 = param_2 + 1;
    puVar5 = &UNK_1019e2798;
    goto code_r0x000101937c77;
  case 0x3b:
    iVar3 = toupper(param_2[1]);
    if ((iVar3 != 0x42) || ((*(uint *)(lVar2 + 0x410) & 0xe0000) != 0x20000))
    goto code_r0x000101937dc2;
    iVar3 = 0;
    for (param_2 = param_2 + 2; (byte)(*param_2 - 0x30U) < 2; param_2 = param_2 + 1) {
      iVar3 = (uint)(*param_2 == '1') + iVar3 * 2;
    }
    break;
  case 0x3f:
    uVar4 = *(uint *)(lRam0000000101fddb40 + 0x410) & 0xe0000;
    if ((uVar4 != 0x80000) && (uVar4 != 0xa0000)) {
      return 0;
    }
    if (param_2[1] != '\'') {
      return 0;
    }
    iVar3 = 0;
    for (param_2 = param_2 + 2; (byte)(*param_2 - 0x30U) < 2; param_2 = param_2 + 1) {
      iVar3 = (uint)(*param_2 == '1') + iVar3 * 2;
    }
    break;
  case 0x45:
    if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe00) != 0x200) {
      return 0;
    }
    bVar8 = param_2[1] == '\'';
code_r0x000101937a69:
    if (!bVar8) {
      return 0;
    }
    param_2 = param_2 + 2;
    puVar5 = &UNK_1019ae520;
    goto code_r0x000101937c77;
  case 0x4c:
    bVar8 = (*(uint *)(lRam0000000101fddb40 + 0x410) & 0x1c000) == 0x10000;
    goto code_r0x000101937aa1;
  case 0x4e:
    bVar8 = (*(uint *)(lRam0000000101fddb40 + 0x410) & 0x1c000) == 0x1c000;
code_r0x000101937aa1:
    if (!bVar8) {
      return 0;
    }
    if (param_2[1] != '\'') {
      return 0;
    }
    param_2 = param_2 + 2;
    puVar5 = &UNK_1019e2798;
    goto code_r0x000101937c77;
  }
  *param_1 = iVar3;
code_r0x000101937dc2:
  if (bVar1) {
    *param_1 = -*param_1;
  }
  return 1;
code_r0x000101937c27:
  if ((*(uint *)(lVar2 + 0x410) & 0x3000) != 0x2000) {
    return 0;
  }
code_r0x000101937c4e:
  if ((*(uint *)(lVar2 + 0x410) & 0x3000) == 0x1000) {
code_r0x0001019379c9:
    return 0;
  }
code_r0x000101937c64:
  if ('9' < cVar6) {
    return 0;
  }
  puVar5 = &UNK_10198f87c;
code_r0x000101937c77:
  iVar3 = qsscanf(param_2,puVar5,param_1);
  if (iVar3 != 1) {
    return 0;
  }
  goto code_r0x000101937dc2;
}

