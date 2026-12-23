// requested: enum_import_names
// resolved: enum_import_names @ 100302ab0


undefined8 enum_import_names(int param_1,undefined8 param_2,undefined8 param_3)

{
  undefined8 *puVar1;
  char cVar2;
  undefined8 uVar3;
  longlong lVar4;
  longlong lStackX_8;
  
                    /* 0x302ab0  402  enum_import_names */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  cVar2 = func_0x000100363b10(puVar1 + 0xe7,*puVar1,&lStackX_8,(longlong)param_1,0x41);
  lVar4 = -1;
  if (cVar2 != '\0') {
    lVar4 = lStackX_8;
  }
  if (lVar4 == -1) {
    uVar3 = 0xffffffff;
  }
  else {
    uVar3 = FUN_1002fef10(*puVar1,lVar4,param_2,param_3);
    if (0 < (int)uVar3) {
      uVar3 = FUN_1002ff040(*puVar1,lVar4,param_2,param_3);
      if (0 < (int)uVar3) {
        uVar3 = FUN_1002fee50(*puVar1,lVar4,param_2,param_3);
      }
    }
  }
  return uVar3;
}

