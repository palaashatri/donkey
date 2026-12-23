// requested: value_repr_t__from_opinfo
// resolved: value_repr_t__from_opinfo @ 100200710


undefined8
value_repr_t__from_opinfo
          (ulonglong *param_1,ulonglong param_2,uint param_3,ulonglong *param_4,ulonglong *param_5)

{
  code *pcVar1;
  ulonglong uVar2;
  undefined4 uVar3;
  uint uVar4;
  undefined8 uVar5;
  
                    /* 0x200710  1852  value_repr_t__from_opinfo */
  if (((uint)param_2 & 0x600) == 0x400) {
    if ((param_2 & 0xf0000000) == 0x50000000) {
      if (param_4 == (ulonglong *)0x0) {
        return 0;
      }
      *param_1 = 10;
      *(int *)(param_1 + 1) = (int)*param_4;
      goto code_r0x000100200903;
    }
    if ((param_2 & 0xf0000000) == 0xd0000000) {
      if (param_4 == (ulonglong *)0x0) {
        return 0;
      }
      *param_1 = 0xc;
      *(short *)(param_1 + 1) = (short)*param_4;
      *(undefined2 *)((longlong)param_1 + 10) = *(undefined2 *)((longlong)param_4 + 2);
      goto code_r0x000100200903;
    }
  }
  uVar4 = (uint)(param_2 >> 0x14) & 0xf;
  switch(uVar4) {
  case 0:
  case 9:
  case 0xb:
  case 0xd:
    *param_1 = 0;
    break;
  case 1:
    *param_1 = 3;
    break;
  case 2:
    *param_1 = 4;
    break;
  case 3:
    *param_1 = 6;
    break;
  case 4:
    *param_1 = 7;
    break;
  case 5:
  case 8:
  case 10:
    if (param_4 == (ulonglong *)0x0) {
      return 0;
    }
    if (uVar4 == 5) {
      *param_1 = 9;
      uVar2 = param_4[1];
      param_1[1] = *param_4;
      param_1[2] = uVar2;
      uVar2 = param_4[3];
      param_1[3] = param_4[2];
      param_1[4] = uVar2;
    }
    else if (uVar4 == 8) {
      *param_1 = 8;
      uVar3 = FUN_1001f8a40(*(undefined8 *)(lRam0000000101fddb40 + 0x668),*param_4,1,0);
      *(undefined4 *)(param_1 + 2) = uVar3;
    }
    else if (uVar4 == 10) {
      *param_1 = 0xb;
      uVar3 = FUN_1001f8a40(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_4[1],1,0);
      *(undefined4 *)(param_1 + 2) = uVar3;
      param_1[1] = param_4[0x21];
    }
    break;
  case 6:
    *param_1 = 1;
    break;
  case 7:
    *param_1 = 2;
    break;
  case 0xc:
    *param_1 = 5;
    break;
  default:
    if (under_debugger == '\0') {
      interr(0xb69);
      pcVar1 = (code *)swi(3);
      uVar5 = (*pcVar1)();
      return uVar5;
    }
    pcVar1 = (code *)swi(3);
    uVar5 = (*pcVar1)();
    return uVar5;
  }
  if ((param_2 >> 0x11 & 1) != 0) {
    if (((uint)param_2 & 0xf00000) == 0x800000) {
      *param_1 = *param_1 | 0x400;
    }
    else {
      *param_1 = *param_1 | 0x100;
    }
  }
  if ((param_2 >> 0x12 & 1) != 0) {
    *param_1 = *param_1 | 0x200;
  }
code_r0x000100200903:
  if ((param_3 >> 0x10 & 1) != 0) {
    *param_1 = *param_1 | 0x800;
  }
  if (param_5 != (ulonglong *)0x0) {
    param_1[5] = *param_5;
    *(int *)(param_1 + 6) = (int)param_5[1];
    uVar4 = (uint)param_1[5];
    if ((uVar4 & 2) != 0) {
      *param_1 = *param_1 | 0x400;
      uVar4 = uVar4 & 0xfffffffd;
      *(uint *)(param_1 + 5) = uVar4;
    }
    if (((uVar4 != 1) || (*(int *)((longlong)param_1 + 0x2c) != 0)) || ((int)param_1[6] != -1)) {
      *param_1 = *param_1 | 0x1000;
    }
  }
  return 1;
}

