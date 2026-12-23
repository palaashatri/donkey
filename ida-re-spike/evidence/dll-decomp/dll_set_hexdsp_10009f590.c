// requested: set_hexdsp
// resolved: set_hexdsp @ 10009f590


void set_hexdsp(undefined8 param_1)

{
  code *pcVar1;
  
                    /* 0x9f590  1638  set_hexdsp */
  if (cRam0000000101fddb48 != '\0') {
    *(undefined8 *)(lRam0000000101fddb40 + 0x60) = param_1;
    return;
  }
  if (under_debugger == '\0') {
    interr(0x73f);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

