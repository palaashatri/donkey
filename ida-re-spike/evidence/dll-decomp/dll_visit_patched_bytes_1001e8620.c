// requested: visit_patched_bytes
// resolved: visit_patched_bytes @ 1001e8620


undefined8
visit_patched_bytes(longlong param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  code *pcVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  undefined8 uVar6;
  undefined8 *puStack_48;
  undefined8 *puStack_40;
  undefined8 *puStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  
                    /* 0x1e8620  1876  visit_patched_bytes */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puStack_48 = (undefined8 *)&UNK_1019aaf50;
  puStack_38 = puVar1;
  uStack_30 = param_3;
  uStack_28 = param_4;
  if (param_1 == 0) {
    uVar6 = 0;
  }
  else {
    uVar6 = FUN_10006ac40(puVar1,param_1);
  }
  uVar4 = FUN_10006af90(puVar1,param_2);
  uVar2 = *puVar1;
  puVar1 = puVar1 + 0xf1;
  puStack_40 = puVar1;
  uVar5 = func_0x000100363890(puVar1,uVar2,uVar6,0x50);
  while( true ) {
    if (uVar4 <= uVar5) {
      return 0;
    }
    pcVar3 = (code *)*puStack_48;
    uVar6 = func_0x000100363820(puVar1,uVar2,uVar5,0x41);
    if (pcVar3 == FUN_1001e67e0) {
      uVar6 = FUN_1001e67e0();
    }
    else {
      uVar6 = (*pcVar3)(&puStack_48,uVar5,uVar6);
    }
    if ((int)uVar6 != 0) break;
    uVar5 = func_0x000100363990(puVar1,uVar2,uVar5,0x50);
  }
  return uVar6;
}

