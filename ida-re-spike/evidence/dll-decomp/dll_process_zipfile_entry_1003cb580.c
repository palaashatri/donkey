// requested: process_zipfile_entry
// resolved: process_zipfile_entry @ 1003cb580


int process_zipfile_entry
              (undefined8 param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4,
              byte param_5)

{
  int iVar1;
  int iVar2;
  longlong lStack_18;
  longlong *plStack_10;
  
                    /* 0x3cb580  1325  process_zipfile_entry */
  lStack_18 = func_0x000101619290();
  if (lStack_18 == 0) {
    return 1;
  }
  plStack_10 = &lStack_18;
  iVar1 = FUN_101618f60(lStack_18,param_2,(param_5 ^ 1) + 1);
  if (iVar1 == 0) {
    iVar2 = FUN_1003cabf0(lStack_18,param_3,param_4);
  }
  else {
    iVar2 = 0;
    if (iVar1 < 0) {
      iVar2 = -iVar1;
    }
  }
  FUN_101618c90(lStack_18);
  return iVar2;
}

