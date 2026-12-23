// requested: reg_update_strlist
// resolved: reg_update_strlist @ 1003c3730


void reg_update_strlist(undefined8 param_1,undefined8 param_2,longlong param_3,undefined8 param_4,
                       undefined1 param_5)

{
  char cVar1;
  int iVar2;
  undefined8 *apuStack_18 [2];
  
                    /* 0x3c3730  1535  reg_update_strlist */
  cVar1 = qgetenv(&UNK_1019c8730,0);
  if ((cVar1 == '\0') && (param_3 - 1U < 1000)) {
    FUN_1003c19c0(apuStack_18,0,param_1,5);
    FUN_1003c29f0(apuStack_18,param_2,param_3,param_4,param_5);
    if (apuStack_18[0][0x123] != 0) {
      RegCloseKey();
    }
    apuStack_18[0][0x123] = 0;
    if ((*(int *)(apuStack_18[0] + 0x124) != 0) &&
       (iVar2 = *(int *)(apuStack_18[0] + 0x124) + -1, *(int *)(apuStack_18[0] + 0x124) = iVar2,
       iVar2 == 0)) {
      ReleaseMutex(apuStack_18[0][0x122]);
      qmutex_unlock(*apuStack_18[0]);
    }
  }
  return;
}

