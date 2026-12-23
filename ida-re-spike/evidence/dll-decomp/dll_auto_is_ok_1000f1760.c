// requested: auto_is_ok
// resolved: auto_is_ok @ 1000f1760


ulonglong auto_is_ok(void)

{
  longlong *plVar1;
  undefined8 *puVar2;
  undefined8 *puVar3;
  undefined8 *puVar4;
  undefined8 *puVar5;
  uint uVar6;
  longlong *plVar7;
  
                    /* 0xf1760  73  auto_is_ok */
  uVar6 = 0;
  puVar4 = (undefined8 *)**(longlong **)(lRam0000000101fddb40 + 0x668);
  plVar1 = puVar4 + 0xbc;
  plVar7 = (longlong *)(*plVar1 + 0x90);
  do {
    if ((*(uint *)(*plVar1 + 0x74) >> (uVar6 & 0x1f) & 1) == 0) {
      puVar2 = (undefined8 *)*plVar7;
      puVar4 = (undefined8 *)puVar2[1];
      puVar3 = puVar4;
      puVar5 = puVar2;
      if (*(char *)((longlong)puVar4 + 0x19) == '\0') {
        do {
          if (puVar3[4] == 0) {
            puVar4 = (undefined8 *)puVar3[2];
          }
          else {
            puVar4 = (undefined8 *)*puVar3;
            puVar5 = puVar3;
          }
          puVar3 = puVar4;
        } while (*(char *)((longlong)puVar4 + 0x19) == '\0');
        if ((puVar5 != puVar2) &&
           (puVar4 = (undefined8 *)(puVar5[5] + -1), puVar4 != (undefined8 *)0xffffffffffffffff)) {
          return (ulonglong)puVar4 & 0xffffffffffffff00;
        }
      }
    }
    uVar6 = uVar6 + 1;
    plVar7 = plVar7 + 9;
    if (0xd < (int)uVar6) {
      return CONCAT71((int7)((ulonglong)puVar4 >> 8),1);
    }
  } while( true );
}

