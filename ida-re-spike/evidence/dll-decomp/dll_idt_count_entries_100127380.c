// requested: idt_count_entries
// resolved: idt_count_entries @ 100127380


void idt_count_entries(longlong *param_1)

{
                    /* 0x127380  931  idt_count_entries
                       0x127380  1787  tiplace_t__enter */
                    /* WARNING: Could not recover jumptable at 0x000100127383. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*param_1 + 0x10))();
  return;
}

