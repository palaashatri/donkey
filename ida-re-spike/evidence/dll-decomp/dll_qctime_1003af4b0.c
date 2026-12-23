// requested: qctime
// resolved: qctime @ 1003af4b0


bool qctime(longlong param_1,ulonglong param_2,int param_3)

{
  int iVar1;
  longlong lStackX_20;
  
                    /* 0x3af4b0  1347  qctime */
  lStackX_20 = (longlong)param_3;
  iVar1 = _ctime64_s(param_1,param_2,&lStackX_20);
  if (iVar1 == 0) {
    if ((8 < param_2) && (*(char *)(param_1 + 8) == ' ')) {
      *(undefined1 *)(param_1 + 8) = 0x30;
      return true;
    }
  }
  else {
    qstrncpy(param_1,&UNK_1019c6af8,param_2);
  }
  return iVar1 == 0;
}

