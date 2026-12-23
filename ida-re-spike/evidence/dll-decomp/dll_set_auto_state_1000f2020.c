// requested: set_auto_state
// resolved: set_auto_state @ 1000f2020


undefined4 set_auto_state(undefined4 param_1)

{
  undefined4 uVar1;
  undefined4 *puVar2;
  undefined4 auStackX_8 [8];
  
                    /* 0xf2020  1606  set_auto_state */
  puVar2 = (undefined4 *)
           (*(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0) + 0x70);
  uVar1 = *puVar2;
  auStackX_8[0] = param_1;
  FUN_1000eae10(puVar2,auStackX_8,0x76);
  return uVar1;
}

