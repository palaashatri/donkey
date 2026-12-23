// requested: make_name_auto
// resolved: make_name_auto @ 100098150


undefined1 make_name_auto(undefined8 param_1)

{
  undefined8 uVar1;
  char cVar2;
  uint7 extraout_var;
  
                    /* 0x98150  1110  make_name_auto */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  FUN_10006d8f0(uVar1,param_1,4);
  if ((extraout_var >> 6 & 1) == 0) {
    return 0;
  }
  FUN_1000771e0(uVar1,param_1,0x8000);
  FUN_10008a540(uVar1,param_1);
  cVar2 = FUN_1000956b0(uVar1,param_1);
  if (cVar2 == '\0') {
    FUN_100090900(uVar1,param_1);
    return 1;
  }
  FUN_100095820();
  return 1;
}

