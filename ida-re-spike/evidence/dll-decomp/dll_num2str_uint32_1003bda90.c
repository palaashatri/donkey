// requested: num2str_uint32
// resolved: num2str_uint32 @ 1003bda90


char * num2str_uint32(char *param_1,undefined8 param_2,int param_3,char param_4)

{
  byte bVar1;
  int iVar2;
  char *pcVar3;
  ulonglong uVar4;
  uint uVar5;
  char cVar6;
  
                    /* 0x3bda90  1241  num2str_uint32 */
  uVar5 = (uint)param_2;
  bVar1 = (byte)param_2;
  if (uVar5 == 0) {
    if (param_3 == 0) {
      param_3 = get_default_radix();
    }
    if (param_3 == 2) {
      uVar4 = 3;
    }
    else if (param_3 == 8) {
      uVar4 = 2;
    }
    else {
      if ((param_3 != 10) && (param_3 != 0x10)) {
        param_3 = 0x10;
      }
      uVar4 = (ulonglong)(param_3 == 10);
    }
    iVar2 = 1;
    if (param_4 != '\0') {
      iVar2 = *(int *)(&UNK_1019c83c8 + uVar4 * 0x80);
    }
    func_0x0001015f0dcc(param_1,0x30,(longlong)iVar2);
    param_1[iVar2] = '\0';
    return param_1 + iVar2;
  }
  if (param_3 == 2) {
    if (param_4 != '\0') {
      pcVar3 = (char *)func_0x0001003bc310();
      *pcVar3 = '\0';
      return pcVar3;
    }
    pcVar3 = (char *)FUN_1003bbdb0(param_1,uVar5 >> 1);
    cVar6 = (bVar1 & 1) + 0x30;
  }
  else {
    if (param_3 != 8) {
      if (param_3 == 10) {
        if (param_4 == '\0') {
          pcVar3 = (char *)FUN_1003bbe10();
          *pcVar3 = '\0';
          return pcVar3;
        }
        pcVar3 = (char *)func_0x0001003bc470();
        *pcVar3 = '\0';
        return pcVar3;
      }
      if (param_3 == 0x10) {
        if (param_4 == '\0') {
          pcVar3 = (char *)FUN_1003bbe60();
          *pcVar3 = '\0';
          return pcVar3;
        }
        pcVar3 = (char *)func_0x0001003bc600();
        *pcVar3 = '\0';
        return pcVar3;
      }
      goto code_r0x0001003bdc62;
    }
    cVar6 = (bVar1 & 7) + 0x30;
    if (param_4 != '\0') {
      param_1[10] = cVar6;
      param_1[9] = ((byte)(uVar5 >> 3) & 7) + 0x30;
      param_1[8] = ((byte)(uVar5 >> 6) & 7) + 0x30;
      param_1[7] = ((byte)(uVar5 >> 9) & 7) + 0x30;
      param_1[6] = ((byte)(uVar5 >> 0xc) & 7) + 0x30;
      param_1[5] = ((byte)(uVar5 >> 0xf) & 7) + 0x30;
      param_1[4] = ((byte)(uVar5 >> 0x12) & 7) + 0x30;
      param_1[3] = ((byte)(uVar5 >> 0x15) & 7) + 0x30;
      bVar1 = (byte)((ulonglong)param_2 >> 0x18);
      param_1[2] = (bVar1 & 7) + 0x30;
      param_1[1] = (bVar1 >> 3 & 7) + 0x30;
      *param_1 = (bVar1 >> 6) + 0x30;
      param_1[0xb] = '\0';
      return param_1 + 0xb;
    }
    pcVar3 = (char *)FUN_1003bbde0();
  }
  param_1 = pcVar3 + 1;
  *pcVar3 = cVar6;
code_r0x0001003bdc62:
  *param_1 = '\0';
  return param_1;
}

