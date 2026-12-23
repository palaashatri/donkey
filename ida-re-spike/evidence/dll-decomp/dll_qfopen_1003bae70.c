// requested: qfopen
// resolved: qfopen @ 1003bae70


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qfopen(undefined8 param_1,undefined8 param_2)

{
  longlong lVar1;
  undefined1 auStack_48 [32];
  undefined1 auStack_28 [24];
  ulonglong uStack_10;
  
                    /* 0x3bae70  1364  qfopen */
  uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_48;
  qstrncpy(auStack_28,param_2,0x14);
  qstrncat(auStack_28,&UNK_1019c834c,0x14);
  lVar1 = FUN_1003ba9c0(param_1,auStack_28,0x40);
  if (lVar1 == 0) {
    func_0x0001003b4090(1);
  }
  FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_48);
  return;
}

