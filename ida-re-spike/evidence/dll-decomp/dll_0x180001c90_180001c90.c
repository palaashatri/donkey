// requested: 0x180001c90
// resolved: FUN_180001c90 @ 180001c90


longlong * FUN_180001c90(void)

{
  code *pcVar1;
  longlong *plVar2;
  longlong lVar3;
  ulonglong uVar4;
  
  plVar2 = (longlong *)qalloc_or_throw(0x4a0);
  if (plVar2 != (longlong *)0x0) {
    lVar3 = get_ph();
    plVar2[1] = lVar3;
    lVar3 = get_ash();
    plVar2[2] = lVar3;
    lVar3 = get_eah();
    plVar2[3] = lVar3;
    plVar2[4] = 0;
    plVar2[5] = 0;
    plVar2[6] = 0;
    plVar2[7] = 0;
    plVar2[8] = 0;
    plVar2[9] = 0;
    plVar2[10] = 0;
    plVar2[0xb] = 0;
    plVar2[0xc] = 0;
    plVar2[0xe] = 0;
    *plVar2 = (longlong)&PTR_FUN_180018b10;
    plVar2[0xd] = (longlong)&PTR_FUN_180018b20;
    plVar2[0x10] = 0;
    plVar2[0xf] = (longlong)&PTR_FUN_180018b00;
    plVar2[0x11] = (longlong)plVar2;
    plVar2[0x12] = 0;
    plVar2[0x13] = 0;
    plVar2[0x14] = 0;
    *(undefined4 *)(plVar2 + 0x15) = 0;
    *(undefined4 *)(plVar2 + 0x16) = 0;
    *(undefined4 *)((longlong)plVar2 + 0xb4) = 0x1010001;
    *(undefined2 *)(plVar2 + 0x17) = 0x101;
    *(undefined1 *)((longlong)plVar2 + 0xba) = 0xff;
    plVar2[0x18] = 0;
    plVar2[0x19] = 0;
    plVar2[0x1a] = 0;
    plVar2[0x1b] = 0;
    plVar2[0x1c] = 0;
    plVar2[0x1d] = 0;
    plVar2[0x1e] = 0;
    plVar2[0x1f] = 0;
    plVar2[0x20] = 0;
    memset(plVar2 + 0x21,0,0x390);
    *(undefined2 *)(plVar2 + 0x93) = 0x100;
    *(undefined1 *)((longlong)plVar2 + 0x49a) = 0;
    if (DAT_180020328 != (longlong *)0x0) {
      if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
        interr(0x7797);
      }
      pcVar1 = (code *)swi(3);
      plVar2 = (longlong *)(*pcVar1)();
      return plVar2;
    }
    DAT_180020328 = plVar2;
  }
  uVar4 = FUN_180008260((longlong)plVar2);
  if ((char)uVar4 != '\0') {
    return plVar2;
  }
  if (plVar2 != (longlong *)0x0) {
    (**(code **)(*plVar2 + 8))(plVar2,1);
  }
  return (longlong *)0x0;
}

