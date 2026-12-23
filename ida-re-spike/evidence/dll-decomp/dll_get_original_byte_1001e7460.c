// requested: get_original_byte
// resolved: get_original_byte @ 1001e7460


undefined8 get_original_byte(undefined8 param_1)

{
  undefined8 *puVar1;
  char cVar2;
  undefined8 uVar3;
  undefined8 uStackX_8;
  
                    /* 0x1e7460  731  get_original_byte */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_10006ac40();
  cVar2 = func_0x000100363820(puVar1 + 0xf1,*puVar1,uVar3,0x1050);
  if (cVar2 == '\0') {
    FUN_10006f6a0(puVar1,&uStackX_8,param_1);
  }
  else {
    uStackX_8 = func_0x000100363820(puVar1 + 0xf1,*puVar1,uVar3,0x41);
  }
  return uStackX_8;
}

