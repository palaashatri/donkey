// requested: fwritebytes
// resolved: fwritebytes @ 1003bb680


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void fwritebytes(undefined8 param_1,longlong param_2,int param_3,int param_4)

{
  undefined1 *puVar1;
  longlong lVar2;
  ulonglong uVar3;
  undefined1 auStack_58 [32];
  undefined1 auStack_38 [32];
  ulonglong uStack_18;
  
                    /* 0x3bb680  510  fwritebytes */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_58;
  uVar3 = (ulonglong)param_3;
  if (uVar3 < 0x21) {
    if (param_4 == 0) {
      if (0 < param_3) {
        func_0x0001015f0de4(auStack_38,param_2,uVar3);
      }
    }
    else {
      param_2 = param_2 + uVar3;
      if (0 < param_3) {
        lVar2 = 0;
        do {
          puVar1 = (undefined1 *)(param_2 + -1);
          param_2 = param_2 + -1;
          auStack_38[lVar2] = *puVar1;
          lVar2 = lVar2 + 1;
        } while (lVar2 < (longlong)uVar3);
      }
    }
    qfwrite(param_1,auStack_38,uVar3);
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_58);
  return;
}

