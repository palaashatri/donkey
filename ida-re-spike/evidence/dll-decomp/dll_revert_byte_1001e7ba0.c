// requested: revert_byte
// resolved: revert_byte @ 1001e7ba0


bool revert_byte(undefined8 param_1)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  undefined8 uVar3;
  char cVar4;
  undefined8 uVar5;
  
                    /* 0x1e7ba0  1575  revert_byte */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar5 = FUN_10006ac40();
  puVar1 = puVar2 + 0xf1;
  cVar4 = func_0x000100363820(puVar1,*puVar2,uVar5,0x1050);
  if (cVar4 != '\0') {
    uVar3 = func_0x000100363820(puVar1,*puVar2,uVar5,0x41);
    FUN_100075c50(puVar2,param_1,uVar3);
    uVar3 = *puVar2;
    func_0x000100363930(puVar1,uVar3,uVar5,0x1050);
    func_0x000100363930(puVar1,uVar3,uVar5,0x41);
  }
  return cVar4 != '\0';
}

