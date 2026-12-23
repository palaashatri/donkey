// requested: save_tinfo
// resolved: save_tinfo @ 1000e23b0


undefined8
save_tinfo(undefined8 *param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4,
          undefined4 param_5)

{
  longlong lVar1;
  undefined8 uVar2;
  undefined4 uVar3;
  
                    /* 0xe23b0  1586  save_tinfo */
  uVar3 = 0;
  lVar1 = FUN_1000d3090(*(undefined8 *)(lRam0000000101fddb40 + 0x668),*param_1,300,0,0,0,0);
  if (lVar1 == -1) {
    uVar2 = FUN_1000db550(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2,param_3,
                          param_4,CONCAT44(uVar3,param_5),0);
  }
  else {
    uVar2 = 0xfffffffb;
  }
  return uVar2;
}

