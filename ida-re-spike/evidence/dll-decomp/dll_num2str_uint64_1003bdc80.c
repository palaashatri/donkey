// requested: num2str_uint64
// resolved: num2str_uint64 @ 1003bdc80


/* WARNING: Removing unreachable block (ram,0x0001003bdb3e) */
/* WARNING: Removing unreachable block (ram,0x0001003bdaf5) */
/* WARNING: Removing unreachable block (ram,0x0001003bdb68) */
/* WARNING: Removing unreachable block (ram,0x0001003bdba1) */
/* WARNING: Removing unreachable block (ram,0x0001003bdc39) */

char * num2str_uint64(char *param_1,ulonglong param_2,int param_3,char param_4)

{
  int iVar1;
  char *pcVar2;
  char *pcVar3;
  ulonglong uVar4;
  char cVar5;
  uint uVar6;
  byte bVar7;
  
                    /* 0x3bdc80  1242  num2str_uint64 */
  if (param_2 == 0) {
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
    iVar1 = 1;
    if (param_4 != '\0') {
      iVar1 = *(int *)(&UNK_1019c83e8 + uVar4 * 0x80);
    }
    func_0x0001015f0dcc(param_1,0x30,(longlong)iVar1);
    param_1[iVar1] = '\0';
    return param_1 + iVar1;
  }
  bVar7 = (byte)(param_2 >> 0x20);
  uVar6 = (uint)(param_2 >> 0x20);
  if ((param_4 != '\0') || (uVar6 != 0)) {
    pcVar2 = param_1;
    if (param_3 == 2) {
      if (param_4 != '\0') {
        pcVar2 = (char *)func_0x0001003bc310(param_1,uVar6);
code_r0x0001003bddd6:
        pcVar2 = (char *)func_0x0001003bc310(pcVar2,param_2 & 0xffffffff);
        *pcVar2 = '\0';
        return pcVar2;
      }
      if (uVar6 != 0) {
        pcVar2 = (char *)FUN_1003bbdb0(param_1,uVar6 >> 1);
        *pcVar2 = (bVar7 & 1) + 0x30;
        pcVar2 = pcVar2 + 1;
      }
      if (pcVar2 != param_1) goto code_r0x0001003bddd6;
      if ((int)param_2 == 0) goto code_r0x0001003bde38;
      pcVar3 = (char *)FUN_1003bbdb0(pcVar2,param_2 >> 1 & 0x7fffffff);
      bVar7 = (byte)param_2 & 1;
    }
    else {
      if (param_3 != 8) {
        if (param_3 == 10) {
          if (param_4 == '\0') {
            pcVar2 = (char *)FUN_1003bc110();
            *pcVar2 = '\0';
            return pcVar2;
          }
          pcVar2 = (char *)FUN_1003bcbf0();
          *pcVar2 = '\0';
          return pcVar2;
        }
        if (param_3 == 0x10) {
          if (param_4 == '\0') {
            pcVar2 = (char *)FUN_1003bc1b0();
            *pcVar2 = '\0';
            return pcVar2;
          }
          pcVar2 = (char *)func_0x0001003bcef0();
          *pcVar2 = '\0';
          return pcVar2;
        }
        goto code_r0x0001003bde38;
      }
      if (param_4 != '\0') {
        pcVar2 = (char *)func_0x0001003bcac0();
        *pcVar2 = '\0';
        return pcVar2;
      }
      pcVar3 = (char *)FUN_1003bc0d0(param_1,param_2 >> 3);
      bVar7 = (byte)param_2 & 7;
    }
    pcVar2 = pcVar3 + 1;
    *pcVar3 = bVar7 + 0x30;
code_r0x0001003bde38:
    *pcVar2 = '\0';
    return pcVar2;
  }
  bVar7 = (byte)param_2;
  if ((uint)param_2 == 0) {
    if (param_3 == 0) {
      get_default_radix();
    }
    func_0x0001015f0dcc(param_1,0x30,1);
    param_1[1] = '\0';
    return param_1 + 1;
  }
  if (param_3 == 2) {
    pcVar2 = (char *)FUN_1003bbdb0(param_1,(uint)param_2 >> 1);
    cVar5 = (bVar7 & 1) + 0x30;
  }
  else {
    if (param_3 != 8) {
      if (param_3 == 10) {
        pcVar2 = (char *)FUN_1003bbe10();
        *pcVar2 = '\0';
        return pcVar2;
      }
      if (param_3 == 0x10) {
        pcVar2 = (char *)FUN_1003bbe60();
        *pcVar2 = '\0';
        return pcVar2;
      }
      goto code_r0x0001003bdc62;
    }
    cVar5 = (bVar7 & 7) + 0x30;
    pcVar2 = (char *)FUN_1003bbde0();
  }
  param_1 = pcVar2 + 1;
  *pcVar2 = cVar5;
code_r0x0001003bdc62:
  *param_1 = '\0';
  return param_1;
}

