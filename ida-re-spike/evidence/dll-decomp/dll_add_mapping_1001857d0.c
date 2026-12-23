// requested: add_mapping
// resolved: add_mapping @ 1001857d0


undefined8 add_mapping(ulonglong param_1,ulonglong param_2,longlong param_3)

{
  ulonglong uVar1;
  undefined8 *puVar2;
  char cVar3;
  ulonglong *puVar4;
  undefined8 uVar5;
  undefined8 uVar6;
  ulonglong uStack_28;
  ulonglong uStack_20;
  ulonglong uStack_18;
  
                    /* 0x1857d0  20  add_mapping */
  uVar1 = param_1 + param_3;
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((param_1 < uVar1) && (param_2 < param_2 + param_3)) {
    puVar4 = (ulonglong *)FUN_10013ab00(puVar2 + 0xfc,uVar1);
    uStack_20 = uVar1;
    while ((puVar4 != (ulonglong *)0x0 && (uVar1 = *puVar4, uVar1 != uStack_20))) {
      puVar4 = (ulonglong *)FUN_10013ab00(puVar2 + 0xfc,uVar1);
      uStack_20 = uVar1;
    }
    uStack_28 = param_1;
    uStack_18 = param_2;
    cVar3 = FUN_10013a660(puVar2 + 0xfc,&uStack_28);
    if (cVar3 != '\0') {
      uVar5 = FUN_1001da070(*puVar2,0x14);
      uVar6 = FUN_1001da070(*puVar2,0x13);
      auto_mark_range(uVar6,uVar5,0x28);
      return 1;
    }
  }
  return 0;
}

