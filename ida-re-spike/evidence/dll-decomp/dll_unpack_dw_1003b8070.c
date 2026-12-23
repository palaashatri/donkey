// requested: unpack_dw
// resolved: unpack_dw @ 1003b8070


ushort unpack_dw(ulonglong *param_1,byte *param_2)

{
  byte bVar1;
  byte bVar2;
  byte *pbVar3;
  byte *pbVar4;
  ushort uVar5;
  
                    /* 0x3b8070  1825  unpack_dw */
  pbVar3 = (byte *)*param_1;
  uVar5 = 0;
  pbVar4 = pbVar3;
  if (pbVar3 < param_2) {
    bVar1 = *pbVar3;
    pbVar4 = pbVar3 + 1;
    uVar5 = (ushort)bVar1;
    if ((char)bVar1 < '\0') {
      if ((bVar1 & 0xc0) == 0xc0) {
        uVar5 = 0;
        if (pbVar4 < param_2) {
          bVar1 = *pbVar4;
          pbVar4 = pbVar3 + 2;
          uVar5 = (ushort)bVar1 << 8;
          if (pbVar4 < param_2) {
            bVar2 = *pbVar4;
            *param_1 = (ulonglong)(pbVar3 + 3);
            return CONCAT11(bVar1,bVar2);
          }
        }
      }
      else if (pbVar4 < param_2) {
        bVar2 = *pbVar4;
        pbVar4 = pbVar3 + 2;
        uVar5 = CONCAT11(bVar1,bVar2) & 0x7fff;
      }
    }
  }
  *param_1 = (ulonglong)pbVar4;
  return uVar5;
}

