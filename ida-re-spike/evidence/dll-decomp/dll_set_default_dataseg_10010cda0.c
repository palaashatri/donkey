// requested: set_default_dataseg
// resolved: set_default_dataseg @ 10010cda0


void set_default_dataseg(undefined8 param_1)

{
  int iVar1;
  undefined8 *puVar2;
  longlong lVar3;
  char cVar4;
  undefined8 *puVar5;
  
                    /* 0x10cda0  1619  set_default_dataseg */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  lVar3 = puVar2[2];
  iVar1 = *(int *)(lVar3 + 0x54);
  if (((*(int *)(lVar3 + 0x44) <= iVar1) && (iVar1 <= *(int *)(lVar3 + 0x48))) &&
     (iVar1 != *(int *)(lVar3 + 0x50))) {
    puVar5 = (undefined8 *)FUN_10013a830(puVar2 + 0xa7);
    while ((puVar5 != (undefined8 *)0x0 &&
           (cVar4 = FUN_10010b0b0(*puVar2,puVar5,iVar1,param_1), cVar4 != '\0'))) {
      puVar5 = (undefined8 *)FUN_10013b240(puVar2 + 0xa7,*puVar5);
    }
  }
  return;
}

