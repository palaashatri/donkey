// requested: idt_get_by_ordinal
// resolved: idt_get_by_ordinal @ 10030de50


void idt_get_by_ordinal(longlong *param_1,int param_2)

{
  code *pcVar1;
  
                    /* 0x30de50  933  idt_get_by_ordinal */
  if (param_2 != 0) {
                    /* WARNING: Could not recover jumptable at 0x00010030de60. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(*param_1 + 0x20))();
    return;
  }
  if (under_debugger == '\0') {
    interr(0x260);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

