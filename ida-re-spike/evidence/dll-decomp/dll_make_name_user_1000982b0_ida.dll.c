// requested: make_name_user
// resolved: make_name_user @ 1000982b0


undefined8 make_name_user(undefined8 param_1)

{
  undefined8 uVar1;
  char cVar2;
  ulonglong uVar3;
  
                    /* 0x982b0  1114  make_name_user */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_10006d8f0(uVar1,param_1,4);
  if ((uVar3 >> 0xe & 1) == 0) {
    return 0;
  }
  if (((uint)uVar3 & 0xc000) == 0x8000) {
    FUN_10008b660(uVar1,param_1);
  }
  FUN_100067260(uVar1,param_1,0x8000);
  cVar2 = FUN_1000956b0(uVar1,param_1);
  if (cVar2 == '\0') {
    FUN_100090900(uVar1,param_1);
    return 1;
  }
  FUN_100095820();
  return 1;
}

