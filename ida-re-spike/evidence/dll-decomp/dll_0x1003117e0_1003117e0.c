// requested: 0x1003117e0
// resolved: FUN_1003117e0 @ 1003117e0


undefined8 FUN_1003117e0(int param_1)

{
  code *pcVar1;
  undefined8 uVar2;
  
  if (param_1 < 6) {
    return *(undefined8 *)(&UNK_1019bc810 + (longlong)param_1 * 0x10);
  }
  if (under_debugger == '\0') {
    interr(0xcf4);
    pcVar1 = (code *)swi(3);
    uVar2 = (*pcVar1)();
    return uVar2;
  }
  pcVar1 = (code *)swi(3);
  uVar2 = (*pcVar1)();
  return uVar2;
}

