// requested: xrefchar
// resolved: xrefchar @ 1000b56d0


undefined8 xrefchar(uint param_1)

{
                    /* 0xb56d0  1893  xrefchar */
  switch(param_1 & 0x1f) {
  case 1:
    return 0x6f;
  case 2:
    return 0x77;
  case 3:
    return 0x72;
  case 4:
    return 0x74;
  case 5:
    return 0x69;
  case 6:
    return 0x73;
  default:
    return 0x3f;
  case 0x10:
    return 0x50;
  case 0x11:
    return 0x70;
  case 0x12:
    return 0x4a;
  case 0x13:
    return 0x6a;
  case 0x14:
    return 0x75;
  case 0x15:
    return 0x5e;
  }
}

