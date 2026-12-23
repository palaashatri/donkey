// requested: dbg_get_input_path
// resolved: dbg_get_input_path @ 1000c0940


/* WARNING: Removing unreachable block (ram,0x0001001da1a2) */
/* WARNING: Removing unreachable block (ram,0x0001001da1ab) */
/* WARNING: Removing unreachable block (ram,0x0001001da1ac) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void dbg_get_input_path(undefined8 param_1,undefined8 param_2)

{
  char cVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined1 auStack_148 [32];
  undefined1 auStack_128 [216];
  undefined *puStack_50;
  undefined *puStack_30;
  longlong lStack_28;
  undefined8 uStack_20;
  ulonglong uStack_18;
  
                    /* 0xc0940  255  dbg_get_input_path */
  lVar2 = lRam0000000101fddb40;
  puStack_30 = &UNK_1000c0966;
  cVar1 = getinf(3);
  if (cVar1 < '\0') {
    uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_148;
    lVar2 = FUN_1001da150(lRam0000000101fddb40,0x61,auStack_128,0x104);
    if (-1 < lVar2) {
      uVar3 = func_0x0001003b49f0(auStack_128);
      qstrncpy(param_1,uVar3,param_2);
      func_0x0001015f0e20(param_1);
    }
    FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_148);
    return;
  }
  lStack_28 = lVar2;
  uStack_20 = 0xffffffffffffffff;
  if (lVar2 != 0) {
    uStack_20 = *(undefined8 *)(lVar2 + 0x5d0);
  }
  uStack_18 = lVar2 + 0x260;
  puStack_50 = &UNK_1001da19d;
  FUN_1001d9370(&lStack_28,&UNK_1019a7100);
  return;
}

