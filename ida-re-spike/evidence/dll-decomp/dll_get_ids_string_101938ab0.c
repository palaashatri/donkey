// requested: get_ids_string
// resolved: get_ids_string @ 101938ab0


ulonglong get_ids_string(uint *param_1)

{
  char cVar1;
  char *pcVar2;
  uint uVar3;
  int iVar4;
  longlong lVar5;
  ulonglong uVar6;
  undefined8 uVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  byte abStackX_8 [8];
  uint auStackX_10 [2];
  
                    /* 0x1938ab0  661  get_ids_string */
  uVar9 = 0;
  if ((((param_1 == (uint *)0x0) || (*(undefined1 **)(param_1 + 2) == (undefined1 *)0x0)) ||
      ((short)param_1[0xc] == 0)) ||
     ((*(longlong *)(param_1 + 0xe) == 0 && (*(longlong *)(param_1 + 0x10) == 0)))) {
    return 0xffffffff;
  }
  **(undefined1 **)(param_1 + 2) = 0;
  if (*(undefined1 **)(param_1 + 8) != (undefined1 *)0x0) {
    **(undefined1 **)(param_1 + 8) = 0;
  }
  if (*(undefined1 **)(param_1 + 6) != (undefined1 *)0x0) {
    **(undefined1 **)(param_1 + 6) = 0;
  }
  param_1[4] = 0xffffffff;
  param_1[5] = 0xffffffff;
  auStackX_10[0] = 0;
  if (*param_1 == 0) {
    uVar8 = *(ulonglong *)(param_1 + 0x12);
    if (uVar8 == param_1[0x15]) {
      return 0xfffffff1;
    }
    *(ulonglong *)(param_1 + 0x12) = uVar8 + 1;
  }
  else {
    uVar8 = 0;
  }
  while( true ) {
    iVar4 = (int)uVar8;
    if (*(longlong *)(param_1 + 0x10) == 0) {
      qfseek(*(undefined8 *)(param_1 + 0xe),(uVar8 & 0xffffffff) << 3,0);
      lVar5 = qfread(*(undefined8 *)(param_1 + 0xe),auStackX_10);
      if (lVar5 != 4) {
        return 0xfffffff7;
      }
    }
    else {
      auStackX_10[0] = *(uint *)(*(longlong *)(param_1 + 0x10) + (ulonglong)(uint)(iVar4 * 2) * 4);
    }
    if ((*param_1 == 0) || (*param_1 == auStackX_10[0])) break;
    uVar8 = (ulonglong)(iVar4 + 1U);
    if (iVar4 + 1U == param_1[0x15]) {
      return 0xfffffff6;
    }
  }
  *param_1 = auStackX_10[0];
  if (*(longlong *)(param_1 + 0x10) == 0) {
    lVar5 = qfread(*(undefined8 *)(param_1 + 0xe),auStackX_10,4);
    if (lVar5 != 4) {
      return 0xfffffff7;
    }
  }
  else {
    auStackX_10[0] = *(uint *)(*(longlong *)(param_1 + 0x10) + 4 + (ulonglong)(uint)(iVar4 * 2) * 4)
    ;
  }
  if ((auStackX_10[0] >> 3 < param_1[0x15]) || (param_1[0x14] <= auStackX_10[0])) {
    return 0xfffffffc;
  }
  if (*(longlong *)(param_1 + 0xe) != 0) {
    uVar8 = (ulonglong)(param_1[0x15] * 8);
    if (*(longlong *)(param_1 + 0x10) == 0) {
      uVar8 = 0;
    }
    qfseek(*(longlong *)(param_1 + 0xe),auStackX_10[0] - uVar8,0);
  }
  if ((ulonglong)param_1[0x14] - 1 < (ulonglong)auStackX_10[0]) {
    return 0xfffffffc;
  }
  if (*(longlong *)(param_1 + 0xe) == 0) {
    abStackX_8[0] = *(byte *)((ulonglong)auStackX_10[0] + *(longlong *)(param_1 + 0x10));
  }
  else {
    lVar5 = qfread(*(longlong *)(param_1 + 0xe),abStackX_8,1);
    if (lVar5 != 1) {
      return 0xfffffff7;
    }
  }
  auStackX_10[0] = auStackX_10[0] + 1;
  if ((abStackX_8[0] & 0x10) != 0) {
    uVar6 = FUN_101938910(param_1,*(undefined8 *)(param_1 + 2),auStackX_10,(short)param_1[0xc]);
    uVar9 = uVar6 & 0xffffffff;
    if ((int)uVar6 < 0) {
      return uVar6;
    }
  }
  if ((abStackX_8[0] & 3) != 0) {
    uVar3 = FUN_101938850(param_1,abStackX_8[0] & 3,auStackX_10);
    param_1[4] = uVar3;
    if (uVar3 == 0xffffffff) {
      return 0xfffffffd;
    }
  }
  if ((abStackX_8[0] & 0xc) == 0) {
    if (param_1[4] == 0) {
      param_1[5] = 0;
    }
  }
  else {
    uVar3 = FUN_101938850(param_1,(abStackX_8[0] & 0xc) >> 2,auStackX_10);
    param_1[5] = uVar3;
    if (uVar3 == 0xffffffff) {
      return 0xfffffffd;
    }
  }
  if (((abStackX_8[0] & 0x20) != 0) &&
     (uVar6 = FUN_101938910(param_1,*(undefined8 *)(param_1 + 8),auStackX_10,(short)param_1[0xc]),
     (int)uVar6 < 0)) {
    return uVar6;
  }
  if (*(longlong *)(param_1 + 6) != 0) {
    iVar4 = 0;
    if ((abStackX_8[0] & 0x40) != 0) {
      uVar6 = FUN_101938910(param_1,*(longlong *)(param_1 + 6),auStackX_10,(short)param_1[0xc]);
      iVar4 = (int)uVar6;
      if (iVar4 < 0) {
        return uVar6;
      }
    }
    param_1[10] = 0;
    pcVar2 = *(char **)(param_1 + 6);
    cVar1 = *pcVar2;
    if ((cVar1 < ' ') && (cVar1 != '\0')) {
      param_1[10] = (int)cVar1;
      uVar7 = func_0x0001015f0e20(pcVar2);
      func_0x0001015f0dc6(pcVar2,pcVar2 + 1,uVar7);
    }
    if (((iVar4 == 0) && ((abStackX_8[0] & 0x80) != 0)) &&
       (uVar6 = func_0x0001015f0e20(*(undefined8 *)(param_1 + 6)),
       uVar6 < (ulonglong)(ushort)param_1[0xc] - 2)) {
      if (*(longlong *)(param_1 + 0xe) == 0) {
        auStackX_10[0] = *(uint *)((ulonglong)auStackX_10[0] + *(longlong *)(param_1 + 0x10));
      }
      else {
        lVar5 = qfread(*(longlong *)(param_1 + 0xe),auStackX_10,4);
        if (lVar5 != 4) {
          return 0xfffffff7;
        }
      }
      if (auStackX_10[0] >> 3 < param_1[0x15]) {
        return 0xfffffffc;
      }
      if (param_1[0x14] <= auStackX_10[0]) {
        return 0xfffffffc;
      }
      if (*(char *)((longlong)param_1 + 0x33) == -1) {
        param_1[0xc] = auStackX_10[0];
        return 0xffffffef;
      }
      if (*(longlong *)(param_1 + 0xe) != 0) {
        qfseek(*(longlong *)(param_1 + 0xe),(ulonglong)auStackX_10[0] - (uVar8 & 0xffffffff),0);
      }
      if (uVar6 != 0) {
        *(undefined1 *)(uVar6 + *(longlong *)(param_1 + 6)) = 0x20;
        uVar6 = uVar6 + 1;
      }
      uVar3 = FUN_101938910(param_1,*(longlong *)(param_1 + 6) + uVar6,auStackX_10,
                            (short)param_1[0xc] - (short)uVar6);
      uVar9 = (ulonglong)uVar3;
    }
  }
  return uVar9;
}

