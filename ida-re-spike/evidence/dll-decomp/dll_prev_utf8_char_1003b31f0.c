// requested: prev_utf8_char
// resolved: prev_utf8_char @ 1003b31f0


undefined8 prev_utf8_char(uint *param_1,ulonglong *param_2,byte *param_3)

{
  byte bVar1;
  byte *pbVar2;
  uint uVar3;
  longlong lVar4;
  byte *pbVar5;
  byte *pbStackX_8;
  
                    /* 0x3b31f0  1306  prev_utf8_char */
  if (param_1 != (uint *)0x0) {
    *param_1 = 0xffffffff;
  }
  pbVar2 = (byte *)*param_2;
  pbVar5 = pbVar2 + -1;
  if (param_3 <= pbVar5) {
    bVar1 = *pbVar5;
    if (-1 < (char)bVar1) {
      if (param_1 != (uint *)0x0) {
        *param_1 = (uint)bVar1;
      }
      *param_2 = (ulonglong)pbVar5;
      return 1;
    }
    if ((bVar1 & 0xc0) == 0x80) {
      lVar4 = 1;
      do {
        pbVar5 = pbVar5 + -1;
        lVar4 = lVar4 + 1;
        if (pbVar5 < param_3) {
          return 0;
        }
        if (4 < lVar4) {
          return 0;
        }
      } while ((*pbVar5 & 0xc0) == 0x80);
      pbStackX_8 = pbVar5;
      uVar3 = get_utf8_char(&pbStackX_8);
      if ((uVar3 != 0xffffffff) && (pbStackX_8 <= pbVar2)) {
        if (param_1 != (uint *)0x0) {
          *param_1 = uVar3;
        }
        *param_2 = (ulonglong)pbVar5;
        return 1;
      }
    }
  }
  return 0;
}

