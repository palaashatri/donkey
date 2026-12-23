// requested: make_name_user
// resolved: make_name_user @ 1000953c0


undefined8 make_name_user(undefined4 param_1)

{
  undefined8 uVar1;
  char cVar2;
  ulonglong uVar3;
  
                    /* 0x953c0  1113  make_name_user */
  uVar1 = *(undefined8 *)(lRam0000000101fc2c48 + 0x5a8);
  uVar3 = FUN_10006bbf0(uVar1,param_1,4);
  if ((uVar3 >> 0xe & 1) == 0) {
    return 0;
  }
  if (((uint)uVar3 & 0xc000) == 0x8000) {
    FUN_100088a40(uVar1,param_1);
  }
  FUN_1000659d0(uVar1,param_1,0x8000);
  cVar2 = FUN_1000928a0(uVar1,param_1);
  if (cVar2 == '\0') {
    FUN_10008da90(uVar1,param_1);
    return 1;
  }
  FUN_100092a10();
  return 1;
}

