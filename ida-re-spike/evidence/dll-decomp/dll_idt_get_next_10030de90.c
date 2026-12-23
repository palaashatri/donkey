// requested: idt_get_next
// resolved: idt_get_next @ 10030de90


void idt_get_next(longlong *param_1)

{
                    /* 0x30de90  935  idt_get_next */
                    /* WARNING: Could not recover jumptable at 0x00010030de93. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*param_1 + 0x18))();
  return;
}

