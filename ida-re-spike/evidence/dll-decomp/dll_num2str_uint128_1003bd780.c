// requested: num2str_uint128
// resolved: num2str_uint128 @ 1003bd780


/* WARNING: Removing unreachable block (ram,0x0001003bdb3e) */
/* WARNING: Removing unreachable block (ram,0x0001003bdc39) */
/* WARNING: Removing unreachable block (ram,0x0001003bdda8) */
/* WARNING: Removing unreachable block (ram,0x0001003bdd54) */
/* WARNING: Removing unreachable block (ram,0x0001003bdaf5) */
/* WARNING: Removing unreachable block (ram,0x0001003bdb68) */
/* WARNING: Removing unreachable block (ram,0x0001003bdba1) */
/* WARNING: Removing unreachable block (ram,0x0001003bdd7e) */
/* WARNING: Removing unreachable block (ram,0x0001003bddce) */
/* WARNING: Removing unreachable block (ram,0x0001003bdce6) */

char * num2str_uint128(char *param_1,ulonglong *param_2,int param_3,char param_4)

{
  char cVar1;
  undefined8 uVar2;
  char *pcVar3;
  char *pcVar4;
  ulonglong uVar5;
  int iVar6;
  char cVar7;
  uint uVar8;
  ulonglong uVar9;
  char cVar10;
  byte bVar11;
  ulonglong uVar12;
  undefined4 uVar13;
  undefined4 uVar14;
  undefined4 uStack_18;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  
                    /* 0x3bd780  1240  num2str_uint128 */
  uVar5 = *param_2;
  if ((uVar5 == 0) && (param_2[1] == 0)) {
    if (param_3 == 0) {
      param_3 = get_default_radix();
    }
    if (param_3 == 2) {
      uVar5 = 3;
    }
    else if (param_3 == 8) {
      uVar5 = 2;
    }
    else {
      if ((param_3 != 10) && (param_3 != 0x10)) {
        param_3 = 0x10;
      }
      uVar5 = (ulonglong)(param_3 == 10);
    }
    iVar6 = 1;
    if (param_4 != '\0') {
      iVar6 = *(int *)(&UNK_1019c8428 + uVar5 * 0x80);
    }
    func_0x0001015f0dcc(param_1,0x30,(longlong)iVar6);
    param_1[iVar6] = '\0';
    return param_1 + iVar6;
  }
  if ((param_4 == '\0') && (param_2[1] == 0)) {
    if (uVar5 == 0) {
      if (param_3 == 0) {
        get_default_radix();
      }
      func_0x0001015f0dcc(param_1,0x30,1);
      param_1[1] = '\0';
      return param_1 + 1;
    }
    bVar11 = (byte)(uVar5 >> 0x20);
    uVar8 = (uint)(uVar5 >> 0x20);
    if (uVar8 != 0) {
      pcVar3 = param_1;
      if (param_3 == 2) {
        if (uVar8 != 0) {
          pcVar3 = (char *)FUN_1003bbdb0(param_1,uVar8 >> 1);
          *pcVar3 = (bVar11 & 1) + 0x30;
          pcVar3 = pcVar3 + 1;
        }
        if (pcVar3 != param_1) {
          pcVar3 = (char *)func_0x0001003bc310(pcVar3,uVar5 & 0xffffffff);
          *pcVar3 = '\0';
          return pcVar3;
        }
        if ((int)uVar5 == 0) goto code_r0x0001003bde38;
        pcVar4 = (char *)FUN_1003bbdb0(pcVar3,uVar5 >> 1 & 0x7fffffff);
        bVar11 = (byte)uVar5 & 1;
      }
      else {
        if (param_3 != 8) {
          if (param_3 == 10) {
            pcVar3 = (char *)FUN_1003bc110();
            *pcVar3 = '\0';
            return pcVar3;
          }
          if (param_3 == 0x10) {
            pcVar3 = (char *)FUN_1003bc1b0();
            *pcVar3 = '\0';
            return pcVar3;
          }
          goto code_r0x0001003bde38;
        }
        pcVar4 = (char *)FUN_1003bc0d0(param_1,uVar5 >> 3);
        bVar11 = (byte)uVar5 & 7;
      }
      pcVar3 = pcVar4 + 1;
      *pcVar4 = bVar11 + 0x30;
code_r0x0001003bde38:
      *pcVar3 = '\0';
      return pcVar3;
    }
    bVar11 = (byte)uVar5;
    if ((uint)uVar5 == 0) {
      if (param_3 == 0) {
        get_default_radix();
      }
      func_0x0001015f0dcc(param_1,0x30,1);
      param_1[1] = '\0';
      return param_1 + 1;
    }
    if (param_3 == 2) {
      pcVar3 = (char *)FUN_1003bbdb0(param_1,(uint)uVar5 >> 1);
      cVar7 = (bVar11 & 1) + 0x30;
    }
    else {
      if (param_3 != 8) {
        if (param_3 == 10) {
          pcVar3 = (char *)FUN_1003bbe10();
          *pcVar3 = '\0';
          return pcVar3;
        }
        if (param_3 == 0x10) {
          pcVar3 = (char *)FUN_1003bbe60();
          *pcVar3 = '\0';
          return pcVar3;
        }
        goto code_r0x0001003bdc62;
      }
      cVar7 = (bVar11 & 7) + 0x30;
      pcVar3 = (char *)FUN_1003bbde0();
    }
    param_1 = pcVar3 + 1;
    *pcVar3 = cVar7;
code_r0x0001003bdc62:
    *param_1 = '\0';
    return param_1;
  }
  pcVar3 = param_1;
  if (param_3 == 2) {
    if (param_4 != '\0') {
      uVar2 = func_0x0001003bc940(param_1,param_2[1]);
      pcVar3 = (char *)func_0x0001003bc940(uVar2,*param_2);
      goto code_r0x0001003bda75;
    }
    uVar5 = param_2[1];
    uVar13 = (undefined4)*param_2;
    uVar14 = *(undefined4 *)((longlong)param_2 + 4);
    if (uVar5 != 0) {
      pcVar4 = (char *)FUN_1003bc0a0(param_1,uVar5 >> 1);
      pcVar3 = pcVar4 + 1;
      *pcVar4 = ((byte)uVar5 & 1) + 0x30;
      if (pcVar3 != param_1) {
        pcVar3 = (char *)func_0x0001003bc940(pcVar3,CONCAT44(uVar14,uVar13));
        goto code_r0x0001003bda75;
      }
    }
    uVar5 = CONCAT44(uVar14,uVar13);
    if (uVar5 == 0) goto code_r0x0001003bda75;
    pcVar3 = (char *)FUN_1003bc0a0(pcVar3,uVar5 >> 1);
    *pcVar3 = ((byte)uVar5 & 1) + 0x30;
  }
  else {
    if (param_3 == 8) {
      uStack_18 = (undefined4)*param_2;
      uStack_14 = *(undefined4 *)((longlong)param_2 + 4);
      uVar12 = *param_2;
      uStack_10 = (undefined4)param_2[1];
      uStack_c = *(undefined4 *)((longlong)param_2 + 0xc);
      uVar5 = param_2[1];
      if (param_4 == '\0') {
        pcVar3 = (char *)FUN_1003bbea0(uStack_18,&uStack_18);
      }
      else {
        pcVar3 = param_1 + 0x2b;
        iVar6 = 0x2b;
        do {
          pcVar3 = pcVar3 + -1;
          uVar9 = ((uVar12 >> 0x20) << 0x20) + (uVar12 & 0xffffffff);
          uVar12 = (longlong)(int)((uVar5 << 0x20) + (uVar12 >> 0x20) >> 3) << 0x20 |
                   uVar9 >> 3 & 0xffffffff;
          uVar5 = ((uVar5 >> 0x20) << 0x20) + (uVar5 & 0xffffffff) >> 3 & 0xffffffff |
                  (uVar5 >> 0x20 & 0xfffffffffffffff8) << 0x1d;
          *pcVar3 = ((byte)uVar9 & 7) + 0x30;
          iVar6 = iVar6 + -1;
        } while (iVar6 != 0);
        pcVar3 = param_1 + 0x2b;
      }
      goto code_r0x0001003bda75;
    }
    if (param_3 == 10) {
      uStack_18 = (undefined4)*param_2;
      uStack_14 = *(undefined4 *)((longlong)param_2 + 4);
      uStack_10 = (undefined4)param_2[1];
      uStack_c = *(undefined4 *)((longlong)param_2 + 0xc);
      if (param_4 == '\0') {
        pcVar3 = (char *)FUN_1003bbf70(uStack_18,&uStack_18);
      }
      else {
        pcVar3 = (char *)FUN_1003bc6d0();
      }
      goto code_r0x0001003bda75;
    }
    if (param_3 != 0x10) goto code_r0x0001003bda75;
    if (param_4 != '\0') {
      uVar2 = func_0x0001003bcef0(param_1,param_2[1]);
      pcVar3 = (char *)func_0x0001003bcef0(uVar2,*param_2);
      goto code_r0x0001003bda75;
    }
    uVar5 = param_2[1];
    cVar10 = '0';
    cVar7 = '7';
    uVar13 = (undefined4)*param_2;
    uVar14 = *(undefined4 *)((longlong)param_2 + 4);
    if (uVar5 != 0) {
      cVar10 = '0';
      cVar7 = '7';
      pcVar3 = (char *)FUN_1003bc170(param_1,uVar5 >> 4);
      bVar11 = (byte)uVar5 & 0xf;
      cVar1 = cVar7;
      if (bVar11 < 10) {
        cVar1 = cVar10;
      }
      *pcVar3 = cVar1 + bVar11;
      pcVar3 = pcVar3 + 1;
      if (pcVar3 != param_1) {
        pcVar3 = (char *)func_0x0001003bcef0(pcVar3,CONCAT44(uVar14,uVar13));
        goto code_r0x0001003bda75;
      }
    }
    uVar5 = CONCAT44(uVar14,uVar13);
    if (uVar5 == 0) goto code_r0x0001003bda75;
    pcVar3 = (char *)FUN_1003bc170(pcVar3,uVar5 >> 4);
    bVar11 = (byte)uVar5 & 0xf;
    if (bVar11 < 10) {
      cVar7 = cVar10;
    }
    *pcVar3 = cVar7 + bVar11;
  }
  pcVar3 = pcVar3 + 1;
code_r0x0001003bda75:
  *pcVar3 = '\0';
  return pcVar3;
}

