// requested: qctime_utc
// resolved: qctime_utc @ 1003af530


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qctime_utc(longlong param_1,ulonglong param_2,int param_3)

{
  int iVar1;
  longlong lVar2;
  char *pcVar3;
  undefined1 auStack_78 [32];
  longlong lStack_58;
  undefined1 auStack_50 [40];
  ulonglong uStack_28;
  
                    /* 0x3af530  1348  qctime_utc */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_78;
  lStack_58 = (longlong)param_3;
  if (((param_3 < 0) || (iVar1 = _gmtime64_s(auStack_50,&lStack_58), iVar1 != 0)) ||
     (iVar1 = asctime_s(param_1,param_2,auStack_50), iVar1 != 0)) {
    qstrncpy(param_1,&UNK_1019c6af8,param_2);
  }
  else {
    if ((8 < param_2) && (*(char *)(param_1 + 8) == ' ')) {
      *(undefined1 *)(param_1 + 8) = 0x30;
    }
    lVar2 = func_0x0001015f0e20(param_1);
    if (lVar2 != 0) {
      pcVar3 = (char *)(param_1 + -1 + lVar2);
      do {
        if ((*pcVar3 < '\0') || (iVar1 = isspace(*pcVar3), iVar1 == 0)) break;
        pcVar3 = pcVar3 + -1;
        lVar2 = lVar2 + -1;
      } while (lVar2 != 0);
    }
    if (lVar2 + 6U <= param_2) {
      qstrncpy(param_1 + lVar2,&UNK_1019c6b0c,6);
    }
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_78);
  return;
}

