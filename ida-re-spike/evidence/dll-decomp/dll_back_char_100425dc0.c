// requested: back_char
// resolved: back_char @ 100425dc0


uint back_char(undefined8 *param_1)

{
  char *pcVar1;
  uint uVar2;
  int iVar3;
  undefined *puVar4;
  char *pcVar5;
  char cStackX_10;
  char cStackX_11;
  char cStackX_12;
  undefined1 uStackX_13;
  byte abStackX_18 [8];
  
                    /* 0x425dc0  83  back_char */
  uVar2 = get_utf8_char();
  if (uVar2 == 0xffffffff) {
    return 0;
  }
  if (0xff < uVar2) {
    return 0x5c;
  }
  cStackX_10 = (char)uVar2;
  if ((byte)(cStackX_10 - 0x30U) < 8) {
    pcVar5 = (char *)*param_1;
    cStackX_11 = *pcVar5;
    if ((byte)(cStackX_11 - 0x30U) < 8) {
      pcVar5 = pcVar5 + 1;
    }
    else {
      cStackX_11 = '\0';
    }
    cStackX_12 = *pcVar5;
    if ((byte)(cStackX_12 - 0x30U) < 8) {
      pcVar5 = pcVar5 + 1;
    }
    else {
      cStackX_12 = '\0';
    }
    puVar4 = &UNK_1019e2798;
    uStackX_13 = 0;
  }
  else {
    switch(cStackX_10) {
    case 'a':
      return 7;
    case 'b':
      return 8;
    default:
      goto code_r0x000100425f69;
    case 'f':
      return 0xc;
    case 'n':
      return 10;
    case 'r':
      return 0xd;
    case 't':
      return 9;
    case 'v':
      return 0xb;
    case 'x':
      pcVar1 = (char *)*param_1;
      if ((*pcVar1 < '\0') || (iVar3 = isxdigit(*pcVar1), iVar3 == 0)) goto code_r0x000100425f69;
      cStackX_10 = *pcVar1;
      pcVar5 = pcVar1 + 1;
      if ((*pcVar5 < '\0') || (iVar3 = isxdigit(*pcVar5), iVar3 == 0)) {
        cStackX_11 = '\0';
      }
      else {
        cStackX_11 = *pcVar5;
        pcVar5 = pcVar1 + 2;
      }
      puVar4 = &UNK_1019ae520;
      cStackX_12 = '\0';
    }
  }
  qsscanf(&cStackX_10,puVar4,abStackX_18);
  uVar2 = (uint)abStackX_18[0];
  *param_1 = pcVar5;
code_r0x000100425f69:
  return uVar2 & 0xff;
}

