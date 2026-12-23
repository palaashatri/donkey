// requested: dirtree_chdir
// resolved: dirtree_chdir @ 100334c80


undefined8 dirtree_chdir(longlong *param_1,undefined8 param_2)

{
  longlong lStack_18;
  char cStack_10;
  
                    /* 0x334c80  340  dirtree_chdir */
  FUN_10033a000(param_1,&lStack_18,param_2);
  if (cStack_10 == '\0') {
    return 3;
  }
  if (lStack_18 == -1) {
    return 2;
  }
  (**(code **)(*param_1 + 0x60))(param_1,param_1[0xc],lStack_18);
  param_1[0xc] = lStack_18;
  return 0;
}

