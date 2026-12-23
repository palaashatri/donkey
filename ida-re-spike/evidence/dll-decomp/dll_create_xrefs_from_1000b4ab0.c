// requested: create_xrefs_from
// resolved: create_xrefs_from @ 1000b4ab0


undefined8 create_xrefs_from(undefined8 param_1)

{
  undefined8 *puVar1;
  uint uVar2;
  undefined8 uVar3;
  
                    /* 0xb4ab0  249  create_xrefs_from */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar2 = FUN_10006d8f0(puVar1,param_1,4);
  if ((uVar2 & 0x600) == 0x600) {
    FUN_1000b6a80(puVar1,param_1,0);
    uVar3 = 1;
  }
  else if ((uVar2 & 0x600) == 0x400) {
    FUN_1000ac860(*puVar1,param_1);
    uVar3 = 1;
  }
  else {
    uVar3 = 0;
  }
  puVar1[0xe0] = 0xffffffffffffffff;
  return uVar3;
}

