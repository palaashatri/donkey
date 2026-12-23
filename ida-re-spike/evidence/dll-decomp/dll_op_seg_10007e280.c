// requested: op_seg
// resolved: op_seg @ 10007e280


undefined1 op_seg(undefined8 param_1,undefined4 param_2)

{
  undefined8 uVar1;
  char cVar2;
  uint uVar3;
  undefined8 unaff_RDI;
  
                    /* 0x7e280  1251  op_seg */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_10006d8f0(uVar1,param_1,4);
  if ((((uVar3 & 0x600) != 0x600) && ((uVar3 & 0x600) != 0x400)) &&
     (cVar2 = create_16bit_data(param_1,2), cVar2 == '\0')) {
    return 0;
  }
  uVar3 = FUN_10006d8f0(uVar1,param_1,4,param_2,unaff_RDI);
  if ((((uVar3 & 0x600) == 0x400) && ((uVar3 & 0xf0000000) == 0xd0000000)) ||
     (cVar2 = FUN_100077630(uVar1,param_1,0x44444404400000,param_2), cVar2 == '\0')) {
    return 0;
  }
  FUN_10006c370(0x11,param_1,param_2);
  return 1;
}

