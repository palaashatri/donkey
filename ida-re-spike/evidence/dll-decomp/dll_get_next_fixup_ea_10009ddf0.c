// requested: get_next_fixup_ea
// resolved: get_next_fixup_ea @ 10009ddf0


ulonglong get_next_fixup_ea(ulonglong param_1)

{
  undefined8 *puVar1;
  code *pcVar2;
  undefined8 *puVar3;
  undefined8 *puVar4;
  ulonglong uVar5;
  undefined8 *puVar6;
  
                    /* 0x9ddf0  709  get_next_fixup_ea */
  puVar1 = *(undefined8 **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 2000);
  puVar3 = (undefined8 *)puVar1[1];
  puVar6 = puVar1;
  if (*(char *)((longlong)puVar1[1] + 0x19) == '\0') {
    do {
      if (param_1 < (ulonglong)puVar3[4]) {
        puVar4 = (undefined8 *)*puVar3;
        puVar6 = puVar3;
      }
      else {
        puVar4 = (undefined8 *)puVar3[2];
      }
      puVar3 = puVar4;
    } while (*(char *)((longlong)puVar4 + 0x19) == '\0');
    if (puVar6 != puVar1) {
      if (param_1 < (ulonglong)puVar6[4]) {
        return puVar6[4];
      }
      if (under_debugger == '\0') {
        interr(0x60b);
        pcVar2 = (code *)swi(3);
        uVar5 = (*pcVar2)();
        return uVar5;
      }
      pcVar2 = (code *)swi(3);
      uVar5 = (*pcVar2)();
      return uVar5;
    }
  }
  return 0xffffffffffffffff;
}

