// requested: idt_get_initial
// resolved: idt_get_initial @ 10030de80


undefined8 idt_get_initial(longlong param_1,longlong *param_2)

{
                    /* 0x30de80  934  idt_get_initial */
  *param_2 = param_1 + 8;
  return 0;
}

