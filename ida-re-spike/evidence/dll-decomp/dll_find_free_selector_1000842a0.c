// requested: find_free_selector
// resolved: find_free_selector @ 1000842a0


longlong find_free_selector(void)

{
  ulonglong uVar1;
  ulonglong uVar2;
  code *pcVar3;
  ulonglong uVar4;
  longlong lVar5;
  ulonglong *puVar6;
  
                    /* 0x842a0  448  find_free_selector */
  lVar5 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c0);
  uVar2 = *(ulonglong *)(lVar5 + 0x20);
  if ((uVar2 == 0) || (puVar6 = *(ulonglong **)(lVar5 + 0x18), puVar6[uVar2 * 2 + -2] == uVar2)) {
    uVar4 = uVar2;
code_r0x0001000842fa:
    return uVar4 + 1;
  }
  uVar4 = 0;
  if (uVar2 != 0) {
    do {
      uVar1 = uVar4 + 1;
      if (*puVar6 != uVar1) goto code_r0x0001000842fa;
      puVar6 = puVar6 + 2;
      uVar4 = uVar1;
    } while (uVar1 < uVar2);
  }
  if (under_debugger == '\0') {
    interr(0x42e);
    pcVar3 = (code *)swi(3);
    lVar5 = (*pcVar3)();
    return lVar5;
  }
  pcVar3 = (code *)swi(3);
  lVar5 = (*pcVar3)();
  return lVar5;
}

