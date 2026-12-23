// requested: 0x130012590
// resolved: FUN_130012590 @ 130012590


undefined8 FUN_130012590(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  undefined8 uVar3;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)qalloc_or_throw(0x200);
  puVar2 = (undefined8 *)0x0;
  if (puVar1 != (undefined8 *)0x0) {
    puVar2 = FUN_1300127c0(puVar1);
  }
  uVar3 = set_module_data(&DAT_130028220,puVar2);
  return uVar3;
}

