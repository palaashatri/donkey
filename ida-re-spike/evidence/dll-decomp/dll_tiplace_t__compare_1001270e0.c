// requested: tiplace_t__compare
// resolved: tiplace_t__compare @ 1001270e0


void tiplace_t__compare(void)

{
  code *pcVar1;
  
                    /* 0x1270e0  1782  tiplace_t__compare */
  if (under_debugger == '\0') {
    interr(0xb94);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

