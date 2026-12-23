// requested: pack_dw
// resolved: pack_dw @ 1003b7dc0


byte * pack_dw(byte *param_1,byte *param_2,ushort param_3)

{
  byte *pbVar1;
  code *pcVar2;
  byte bVar3;
  byte bVar4;
  byte *pbVar5;
  byte *pbVar6;
  
                    /* 0x3b7dc0  1263  pack_dw */
  if ((longlong)param_2 - (longlong)param_1 < 0) {
code_r0x0001003b7e5b:
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar2 = (code *)swi(3);
      pbVar6 = (byte *)(*pcVar2)();
      return pbVar6;
    }
    pcVar2 = (code *)swi(3);
    pbVar6 = (byte *)(*pcVar2)();
    return pbVar6;
  }
  bVar4 = (byte)param_3;
  pbVar6 = param_1;
  if (param_3 < 0x80) {
    if (param_1 < param_2) {
      *param_1 = bVar4;
      return param_1 + 1;
    }
  }
  else {
    bVar3 = (byte)(param_3 >> 8);
    if (param_3 < 0x4000) {
      if (param_1 < param_2) {
        *param_1 = bVar3 | 0x80;
        pbVar6 = param_1 + 1;
        if (pbVar6 < param_2) {
          *pbVar6 = bVar4;
          return param_1 + 2;
        }
      }
    }
    else {
      pbVar5 = param_1;
      if (param_1 < param_2) {
        pbVar5 = param_1 + 1;
        *param_1 = 0xff;
      }
      if ((longlong)param_2 - (longlong)pbVar5 < 0) goto code_r0x0001003b7e5b;
      pbVar6 = pbVar5;
      if (pbVar5 < param_2) {
        *pbVar5 = bVar3;
        pbVar1 = pbVar5 + 1;
        pbVar6 = pbVar1;
        if (pbVar1 < param_2) {
          pbVar6 = pbVar5 + 2;
          *pbVar1 = bVar4;
        }
      }
    }
  }
  return pbVar6;
}

