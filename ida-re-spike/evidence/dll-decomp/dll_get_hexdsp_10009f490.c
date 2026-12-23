// requested: get_hexdsp
// resolved: get_hexdsp @ 10009f490


undefined8 get_hexdsp(void)

{
                    /* 0x9f490  642  get_hexdsp */
  if (cRam0000000101fddb48 == '\0') {
    return 0;
  }
  return *(undefined8 *)(lRam0000000101fddb40 + 0x60);
}

