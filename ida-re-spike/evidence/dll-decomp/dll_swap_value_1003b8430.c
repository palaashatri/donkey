// requested: swap_value
// resolved: swap_value @ 1003b8430


void swap_value(uint *param_1,uint *param_2,int param_3)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  undefined8 uVar4;
  undefined8 uVar5;
  
                    /* 0x3b8430  1757  swap_value */
  if (param_3 == 1) {
    *(char *)param_1 = (char)*param_2;
  }
  else {
    if (param_3 == 2) {
      *(ushort *)param_1 = (ushort)*param_2 >> 8 | (ushort)*param_2 << 8;
      return;
    }
    if (param_3 == 4) {
      uVar1 = *param_2;
      *param_1 = uVar1 >> 0x18 | (uVar1 & 0xff0000) >> 8 | (uVar1 & 0xff00) << 8 | uVar1 << 0x18;
      return;
    }
    if (param_3 == 8) {
      uVar4 = swap64(*(undefined8 *)param_2);
      *(undefined8 *)param_1 = uVar4;
      return;
    }
    if (param_3 == 0x10) {
      if (param_1 != param_2) {
        uVar1 = param_2[1];
        uVar2 = param_2[2];
        uVar3 = param_2[3];
        *param_1 = *param_2;
        param_1[1] = uVar1;
        param_1[2] = uVar2;
        param_1[3] = uVar3;
      }
      uVar4 = swap64(*(undefined8 *)param_1);
      uVar5 = swap64(*(undefined8 *)(param_1 + 2));
      *(undefined8 *)param_1 = uVar5;
      *(undefined8 *)(param_1 + 2) = uVar4;
      return;
    }
  }
  return;
}

