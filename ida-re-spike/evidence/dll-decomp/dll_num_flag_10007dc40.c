// requested: num_flag
// resolved: num_flag @ 10007dc40


undefined8 num_flag(void)

{
  longlong lVar1;
  uint uVar2;
  
                    /* 0x7dc40  1243  num_flag */
  lVar1 = get_ph();
  uVar2 = *(uint *)(lVar1 + 8) & 0xc0;
  if (uVar2 == 0x40) {
    return 0x77777707700000;
  }
  if (uVar2 == 0x80) {
    return 0x22222202200000;
  }
  if (uVar2 == 0xc0) {
    return 0x66666606600000;
  }
  return 0x11111101100000;
}

