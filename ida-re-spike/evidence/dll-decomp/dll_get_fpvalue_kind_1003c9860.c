// requested: get_fpvalue_kind
// resolved: get_fpvalue_kind @ 1003c9860


char get_fpvalue_kind(longlong param_1)

{
  ushort *puVar1;
  ushort uVar2;
  int iVar3;
  ushort *puVar4;
  
                    /* 0x3c9860  626  get_fpvalue_kind */
  uVar2 = *(ushort *)(param_1 + 0xe);
  if (((uVar2 & 0x7fff) == 0) || ((uVar2 & 0x7fff) != 0x7fff)) {
    return '\x01';
  }
  puVar4 = (ushort *)(param_1 + 0xc);
  if ((*puVar4 & 0x7fff) == 0) {
    iVar3 = 1;
    while (puVar1 = puVar4 + -1, puVar4 = puVar4 + -1, *puVar1 == 0) {
      iVar3 = iVar3 + 1;
      if (6 < iVar3) {
        return ((uVar2 & 0x8000) != 0) + '\x03';
      }
    }
  }
  return '\x02';
}

