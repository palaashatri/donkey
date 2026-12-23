// requested: dirtree_rmdir
// resolved: dirtree_rmdir @ 10033c160


undefined1 dirtree_rmdir(undefined8 param_1,undefined8 param_2)

{
  undefined1 uVar1;
  longlong lVar2;
  undefined8 auStackX_10 [3];
  undefined1 auStack_18 [16];
  
                    /* 0x33c160  366  dirtree_rmdir */
  auStackX_10[0] = param_2;
  lVar2 = FUN_1003394f0(param_1,auStackX_10);
  if (lVar2 == -1) {
    return 5;
  }
  FUN_1003366c0(param_1,auStack_18,lVar2,auStackX_10[0]);
  uVar1 = FUN_10033a3c0(param_1,lVar2,auStack_18);
  return uVar1;
}

