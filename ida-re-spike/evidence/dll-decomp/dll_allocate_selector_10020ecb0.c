// requested: allocate_selector
// resolved: allocate_selector @ 10020ecb0


undefined8 allocate_selector(undefined8 param_1)

{
  undefined8 uVar1;
  undefined8 uVar2;
  
                    /* 0x20ecb0  42  allocate_selector */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar2 = FUN_100080990(uVar1);
  FUN_1000836b0(uVar1,uVar2,param_1);
  return uVar2;
}

