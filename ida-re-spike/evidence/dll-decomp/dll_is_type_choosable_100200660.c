// requested: is_type_choosable
// resolved: is_type_choosable @ 100200660


bool is_type_choosable(undefined8 param_1,undefined4 param_2)

{
  undefined8 *puVar1;
  char cVar2;
  undefined8 uVar3;
  undefined8 auStackX_18 [2];
  
                    /* 0x200660  1033  is_type_choosable */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_1001f88c0(puVar1,param_1,param_2);
  auStackX_18[0] = FUN_10006ac40(puVar1,uVar3);
  cVar2 = func_0x000100363820(auStackX_18,*puVar1,0,0x1041);
  return cVar2 == '\0';
}

