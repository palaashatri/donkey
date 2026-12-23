// requested: enum_type_data_t__get_value_repr
// resolved: enum_type_data_t__get_value_repr @ 1001882b0


undefined8 enum_type_data_t__get_value_repr(longlong param_1,ulonglong *param_2)

{
  byte bVar1;
  uint uVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  
                    /* 0x1882b0  404  enum_type_data_t__get_value_repr */
  *param_2 = 0;
  uVar2 = *(byte *)(param_1 + 0x34) & 0x60;
  if ((*(byte *)(param_1 + 0x34) & 0x60) == 0) {
    if ((*(uint *)(param_1 + 0x30) >> 9 & 1) != 0) {
      uVar4 = 1;
      goto code_r0x000100188302;
    }
    if ((*(uint *)(param_1 + 0x30) >> 8 & 1) != 0) {
      uVar4 = 2;
      goto code_r0x000100188302;
    }
  }
  else {
    if (uVar2 == 0x20) {
      uVar4 = 6;
      goto code_r0x000100188302;
    }
    if ((uVar2 - 0x40 & 0xffffffdf) == 0) {
      uVar4 = 4;
      goto code_r0x000100188302;
    }
  }
  uVar4 = 3;
code_r0x000100188302:
  *param_2 = uVar4;
  bVar1 = *(byte *)(param_1 + 0x34) & 0x60;
  if ((bVar1 == 0x40) || ((bVar1 == 0 && ((*(uint *)(param_1 + 0x30) & 0x400) != 0)))) {
    uVar4 = uVar4 | 0x400;
  }
  *param_2 = uVar4;
  uVar3 = uVar4 | 0x800;
  if ((*(uint *)(param_1 + 0x30) & 0x800) == 0) {
    uVar3 = uVar4;
  }
  *param_2 = uVar3;
  return 0;
}

