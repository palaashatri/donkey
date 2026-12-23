// requested: pack_dq
// resolved: pack_dq @ 1003b7ce0


byte * pack_dq(undefined8 param_1,byte *param_2,ulonglong param_3)

{
  code *pcVar1;
  byte bVar2;
  byte *pbVar3;
  byte bVar4;
  uint uVar5;
  undefined8 unaff_RDI;
  ulonglong uVar6;
  byte *pbVar7;
  
                    /* 0x3b7ce0  1261  pack_dq */
  pbVar3 = (byte *)pack_dd();
  uVar5 = (uint)(param_3 >> 0x20);
  if ((longlong)param_2 - (longlong)pbVar3 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar1 = (code *)swi(3);
      pbVar3 = (byte *)(*pcVar1)();
      return pbVar3;
    }
    pcVar1 = (code *)swi(3);
    pbVar3 = (byte *)(*pcVar1)();
    return pbVar3;
  }
  bVar4 = (byte)(param_3 >> 0x20);
  if (uVar5 < 0x80) {
    if (pbVar3 < param_2) {
      *pbVar3 = bVar4;
      pbVar3 = pbVar3 + 1;
    }
    return pbVar3;
  }
  bVar2 = (byte)(param_3 >> 0x28);
  if (uVar5 < 0x4000) {
    pbVar7 = pbVar3;
    if (pbVar3 < param_2) {
      *pbVar3 = bVar2 | 0x80;
      pbVar7 = pbVar3 + 1;
      if (pbVar7 < param_2) {
        *pbVar7 = bVar4;
        pbVar7 = pbVar3 + 2;
      }
    }
    return pbVar7;
  }
  uVar6 = (ulonglong)(uVar5 >> 0x10);
  if (uVar5 < 0x20000000) {
    uVar6 = param_3 >> 0x30 | 0xc000;
    pbVar7 = pbVar3;
  }
  else {
    *pbVar3 = 0xff;
    pbVar7 = pbVar3 + 1;
  }
  pbVar3 = (byte *)FUN_1003b7bd0(pbVar7,param_2,uVar6,pbVar3,unaff_RDI);
  if ((longlong)param_2 - (longlong)pbVar3 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar1 = (code *)swi(3);
      pbVar3 = (byte *)(*pcVar1)();
      return pbVar3;
    }
    pcVar1 = (code *)swi(3);
    pbVar3 = (byte *)(*pcVar1)();
    return pbVar3;
  }
  pbVar7 = pbVar3;
  if (pbVar3 < param_2) {
    *pbVar3 = bVar2;
    pbVar7 = pbVar3 + 1;
    if (pbVar7 < param_2) {
      *pbVar7 = bVar4;
      pbVar7 = pbVar3 + 2;
    }
  }
  return pbVar7;
}

