// requested: new_til
// resolved: new_til @ 100285970


undefined8 new_til(longlong param_1)

{
  undefined8 uVar1;
  undefined8 uVar2;
  
                    /* 0x285970  1227  new_til */
  if (param_1 == 0) {
    return 0;
  }
  uVar1 = *(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x688);
  uVar2 = FUN_100275c50(param_1);
  FUN_100280590(uVar1,uVar2);
  return uVar2;
}

