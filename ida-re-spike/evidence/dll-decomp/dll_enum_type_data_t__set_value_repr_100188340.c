// requested: enum_type_data_t__set_value_repr
// resolved: enum_type_data_t__set_value_repr @ 100188340


undefined8 enum_type_data_t__set_value_repr(longlong param_1,ulonglong *param_2)

{
  ulonglong uVar1;
  byte bVar2;
  uint uVar3;
  byte bVar4;
  int iVar5;
  
                    /* 0x188340  405  enum_type_data_t__set_value_repr */
  uVar1 = *param_2;
  if (uVar1 != 0) {
    iVar5 = 0x10;
    uVar3 = (uint)uVar1 & 0xf;
    if (uVar3 == 1) {
      iVar5 = 2;
    }
    else if (uVar3 == 2) {
      iVar5 = 8;
    }
    else if (uVar3 != 3) {
      if (uVar3 == 4) {
        iVar5 = 10;
      }
      else if (uVar3 == 6) {
        iVar5 = 1;
      }
    }
    bVar4 = *(byte *)(param_1 + 0x34) & 0x9f;
    *(byte *)(param_1 + 0x34) = bVar4;
    uVar3 = *(uint *)(param_1 + 0x30) & 0xfffffcff | 0x400;
    if ((uVar1 & 0x400) == 0) {
      uVar3 = *(uint *)(param_1 + 0x30) & 0xfffff8ff;
    }
    *(uint *)(param_1 + 0x30) = uVar3;
    if (iVar5 == 1) {
      *(byte *)(param_1 + 0x34) = bVar4 | 0x20;
    }
    else if (iVar5 == 2) {
      uVar3 = uVar3 | 0x200;
      *(uint *)(param_1 + 0x30) = uVar3;
    }
    else if (iVar5 == 8) {
      uVar3 = uVar3 | 0x100;
      *(uint *)(param_1 + 0x30) = uVar3;
    }
    else if (iVar5 == 10) {
      bVar2 = 0x60;
      if ((uVar1 & 0x400) != 0) {
        bVar2 = 0x40;
      }
      *(byte *)(param_1 + 0x34) = bVar2 | bVar4;
    }
    if (((uint)*param_2 >> 0xb & 1) != 0) {
      *(uint *)(param_1 + 0x30) = uVar3 | 0x800;
      return 0;
    }
    *(uint *)(param_1 + 0x30) = uVar3 & 0xfffff7ff;
  }
  return 0;
}

