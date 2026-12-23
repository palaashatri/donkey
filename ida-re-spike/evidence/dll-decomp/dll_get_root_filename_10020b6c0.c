// requested: get_root_filename
// resolved: get_root_filename @ 10020b6c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_root_filename(undefined8 param_1,undefined8 param_2)

{
  longlong lVar1;
  undefined8 uVar2;
  undefined1 auStack_148 [32];
  undefined1 auStack_128 [272];
  ulonglong uStack_18;
  
                    /* 0x20b6c0  764  get_root_filename */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_148;
  lVar1 = FUN_1001da150(uRam0000000101fddb40,0x61,auStack_128,0x104);
  if (-1 < lVar1) {
    uVar2 = func_0x0001003b49f0(auStack_128);
    qstrncpy(param_1,uVar2,param_2);
    func_0x0001015f0e20(param_1);
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_148);
  return;
}

