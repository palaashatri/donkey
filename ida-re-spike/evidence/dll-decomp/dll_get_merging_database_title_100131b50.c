// requested: get_merging_database_title
// resolved: get_merging_database_title @ 100131b50


undefined8 get_merging_database_title(int param_1)

{
  code *pcVar1;
  ulonglong uVar2;
  undefined8 uVar3;
  
                    /* 0x131b50  693  get_merging_database_title */
  uVar2 = (ulonglong)param_1;
  if (2 < uVar2) {
    if (under_debugger == '\0') {
      interr(0xa8a);
      pcVar1 = (code *)swi(3);
      uVar3 = (*pcVar1)();
      return uVar3;
    }
    pcVar1 = (code *)swi(3);
    uVar3 = (*pcVar1)();
    return uVar3;
  }
  if (*(ulonglong *)(uVar2 * 0x18 + 0x101fddce8) < 2) {
    return 0;
  }
  return *(undefined8 *)(uVar2 * 0x18 + 0x101fddce0);
}

