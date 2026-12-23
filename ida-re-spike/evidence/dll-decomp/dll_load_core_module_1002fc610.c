// requested: load_core_module
// resolved: load_core_module @ 1002fc610


uint load_core_module(undefined8 param_1,undefined8 param_2)

{
  undefined8 uVar1;
  uint uVar2;
  
                    /* 0x2fc610  1072  load_core_module */
  uVar2 = FUN_1002fc480();
  if (uVar2 == 0) {
    return 1;
  }
  if (0 < (int)uVar2) {
    uVar1 = func_0x0001003bf660(&UNK_1019bb3a0,9,uVar2);
    uVar2 = FUN_10004bc80(&UNK_1019986e8,param_2,uVar1);
  }
  return uVar2 & 0xffffff00;
}

