// requested: 0x1300223a0
// resolved: FUN_1300223a0 @ 1300223a0


undefined8 FUN_1300223a0(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  undefined8 uVar3;
  
  if (param_2 != 0x59) {
    return 0;
  }
  puVar1 = (undefined8 *)qalloc_or_throw(0x2b0);
  puVar2 = (undefined8 *)0x0;
  if (puVar1 != (undefined8 *)0x0) {
    puVar2 = FUN_130022440(puVar1);
  }
  uVar3 = set_module_data(&DAT_130078fe0,puVar2);
  return uVar3;
}

