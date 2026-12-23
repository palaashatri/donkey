// requested: reg_read_strlist
// resolved: reg_read_strlist @ 1003c3360


void reg_read_strlist(undefined8 param_1,undefined8 param_2)

{
  int iVar1;
  undefined8 *apuStack_18 [2];
  
                    /* 0x3c3360  1530  reg_read_strlist */
  FUN_1003c19c0(apuStack_18,0,param_2,4);
  FUN_1003c2210(apuStack_18,param_1);
  if (apuStack_18[0][0x123] != 0) {
    RegCloseKey();
  }
  apuStack_18[0][0x123] = 0;
  if ((*(int *)(apuStack_18[0] + 0x124) != 0) &&
     (iVar1 = *(int *)(apuStack_18[0] + 0x124) + -1, *(int *)(apuStack_18[0] + 0x124) = iVar1,
     iVar1 == 0)) {
    ReleaseMutex(apuStack_18[0][0x122]);
    qmutex_unlock(*apuStack_18[0]);
  }
  return;
}

