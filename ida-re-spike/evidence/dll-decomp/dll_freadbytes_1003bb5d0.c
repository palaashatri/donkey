// requested: freadbytes
// resolved: freadbytes @ 1003bb5d0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void freadbytes(undefined8 param_1,undefined1 *param_2,int param_3,int param_4)

{
  longlong lVar1;
  undefined1 *puVar2;
  longlong lVar3;
  undefined1 auStack_68 [32];
  undefined1 auStack_48 [32];
  ulonglong uStack_28;
  
                    /* 0x3bb5d0  490  freadbytes */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
  lVar3 = (longlong)param_3;
  lVar1 = qfread(param_1,auStack_48,lVar3);
  if (lVar1 == lVar3) {
    if (param_4 == 0) {
      if (0 < lVar3) {
        puVar2 = param_2;
        do {
          *puVar2 = puVar2[(longlong)(auStack_48 + -(longlong)param_2)];
          puVar2 = puVar2 + 1;
        } while ((longlong)puVar2 - (longlong)param_2 < lVar3);
      }
    }
    else {
      param_2 = param_2 + lVar3;
      if (0 < lVar3) {
        lVar1 = 0;
        do {
          puVar2 = auStack_48 + lVar1;
          param_2 = param_2 + -1;
          lVar1 = lVar1 + 1;
          *param_2 = *puVar2;
        } while (lVar1 < lVar3);
      }
    }
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_68);
  return;
}

