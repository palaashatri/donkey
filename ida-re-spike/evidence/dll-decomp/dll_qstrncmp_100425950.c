// requested: qstrncmp
// resolved: qstrncmp @ 100425950


int qstrncmp(longlong param_1,ushort *param_2,ulonglong param_3)

{
  ushort uVar1;
  ushort uVar2;
  ulonglong uVar3;
  int iVar4;
  
                    /* 0x425950  1439  qstrncmp */
  uVar3 = 0;
  if (param_3 != 0) {
    param_1 = param_1 - (longlong)param_2;
    do {
      uVar1 = *(ushort *)(param_1 + (longlong)param_2);
      uVar2 = *param_2;
      param_2 = param_2 + 1;
      iVar4 = (uint)uVar1 - (uint)uVar2;
      if ((iVar4 != 0) || (uVar1 == 0)) {
        return iVar4;
      }
      uVar3 = uVar3 + 1;
    } while (uVar3 < param_3);
  }
  return 0;
}

