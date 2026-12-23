// requested: dirtree_change_rank
// resolved: dirtree_change_rank @ 10033b8d0


char dirtree_change_rank(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  char cVar1;
  ulonglong uVar2;
  undefined8 uStackX_10;
  longlong lStack_28;
  char cStack_20;
  longlong lStack_18;
  char cStack_10;
  
                    /* 0x33b8d0  339  dirtree_change_rank */
  lStack_18 = -1;
  cStack_10 = 0;
  uStackX_10 = param_2;
  uVar2 = FUN_1003394f0(param_1,&uStackX_10);
  if (uVar2 == 0xffffffffffffffff) {
    cVar1 = '\x05';
  }
  else {
    FUN_1003366c0(param_1,&lStack_28,uVar2,uStackX_10);
    if (lStack_28 == -1) {
      cVar1 = (cStack_20 == '\0') + '\x02';
    }
    else {
      lStack_18 = lStack_28;
      cStack_10 = cStack_20;
      FUN_100335ca0(param_1,uVar2 & 0xffffffff,&lStack_18,param_3,param_2);
      cVar1 = '\0';
    }
  }
  return cVar1;
}

