// requested: 0x13000d9a0
// resolved: FUN_13000d9a0 @ 13000d9a0


ulonglong FUN_13000d9a0(longlong param_1,uint *param_2,uint param_3)

{
  uint *puVar1;
  int iVar2;
  ulonglong uVar3;
  uint uVar4;
  ulonglong uVar5;
  longlong lVar6;
  longlong lVar7;
  
  if (param_3 == 0x80) {
LAB_13000decf:
    *param_2 = 0;
    if (*(longlong *)(param_2 + 2) != 0) {
      param_2[4] = 0;
      param_2[5] = 0;
      qfree();
      param_2[2] = 0;
      param_2[3] = 0;
      param_2[6] = 0;
      param_2[7] = 0;
    }
    if (*(longlong *)(param_2 + 8) != 0) {
      param_2[10] = 0;
      param_2[0xb] = 0;
      qfree();
      param_2[8] = 0;
      param_2[9] = 0;
      param_2[0xc] = 0;
      param_2[0xd] = 0;
    }
    uVar4 = *param_2;
    uVar5 = (ulonglong)uVar4;
    param_2[1] = param_2[4];
    if ((uVar4 == 2) || (uVar5 = (ulonglong)(uVar4 - 4), (uVar4 - 4 & 0xfffffffd) == 0)) {
      param_2[1] = param_2[4] + param_2[10];
    }
    return CONCAT71((int7)(uVar5 >> 8),1);
  }
  uVar5 = (ulonglong)param_3;
  if (param_3 < 0x11) {
    uVar5 = getinf(99);
  }
  uVar4 = (uint)uVar5;
  if (((uVar4 == 0xb0) || (uVar4 == 0x100)) && (uVar5 = FUN_13000ec80(uVar4), (char)uVar5 == '\0'))
  goto LAB_13000decf;
  if (param_3 != 0xb0) {
    if ((param_3 == 0x70) || (param_3 == 0x40)) {
      iVar2 = *(int *)(param_1 + 0x78);
      if ((iVar2 == 0) || (iVar2 == 4)) {
        FUN_130010e20((longlong)param_2,0,10,0x11);
        *param_2 = 1;
        param_2[1] = 8;
        return 1;
      }
      if ((iVar2 - 1U < 2) || (uVar5 = (ulonglong)(iVar2 - 5U), iVar2 - 5U < 3)) {
        FUN_130010e20((longlong)param_2,0,10,0x11);
        FUN_130010e20((longlong)param_2,1,0x2a,0x31);
        *param_2 = 6;
        param_2[1] = 0x10;
        return 1;
      }
    }
    return uVar5 & 0xffffffffffffff00;
  }
  lVar7 = 0;
  if (*(longlong *)(param_2 + 2) != 0) {
    param_2[4] = 0;
    param_2[5] = 0;
    qfree();
    param_2[2] = 0;
    param_2[3] = 0;
    param_2[6] = 0;
    param_2[7] = 0;
  }
  uVar3 = *(ulonglong *)(param_2 + 4);
  uVar5 = uVar3 + 8;
  if (uVar3 < uVar5) {
    lVar6 = 0;
    if (*(ulonglong *)(param_2 + 6) < uVar5) {
      lVar6 = qvector_reserve(param_2 + 2,0,uVar5,4);
      *(longlong *)(param_2 + 2) = lVar6;
    }
    memset((void *)(lVar6 + *(longlong *)(param_2 + 4) * 4),0,
           (uVar5 - *(longlong *)(param_2 + 4)) * 4);
LAB_13000da91:
    *(ulonglong *)(param_2 + 4) = uVar5;
  }
  else if ((uVar5 != uVar3) && (uVar5 < uVar3)) goto LAB_13000da91;
  puVar1 = param_2 + 2;
  *(undefined4 *)(*(longlong *)puVar1 + uVar3 * 4) = 10;
  *(undefined4 *)(*(longlong *)(param_2 + 2) + 4 + uVar3 * 4) = 0xb;
  *(undefined4 *)(*(longlong *)(param_2 + 2) + 8 + uVar3 * 4) = 0xc;
  *(undefined4 *)(*(longlong *)(param_2 + 2) + 0xc + uVar3 * 4) = 0xd;
  *(undefined4 *)(*(longlong *)(param_2 + 2) + 0x10 + uVar3 * 4) = 0xe;
  *(undefined4 *)(*(longlong *)(param_2 + 2) + 0x14 + uVar3 * 4) = 0xf;
  *(undefined4 *)(*(longlong *)(param_2 + 2) + 0x18 + uVar3 * 4) = 0x10;
  *(undefined4 *)(*(longlong *)(param_2 + 2) + 0x1c + uVar3 * 4) = 0x11;
  uVar3 = *(ulonglong *)(param_2 + 4);
  uVar5 = uVar3 + 2;
  if (uVar3 < uVar5) {
    if (*(ulonglong *)(param_2 + 6) < uVar5) {
      lVar6 = qvector_reserve(puVar1,*(longlong *)puVar1,uVar5,4);
      *(longlong *)puVar1 = lVar6;
    }
    memset((void *)(*(longlong *)puVar1 + *(longlong *)(param_2 + 4) * 4),0,
           (uVar5 - *(longlong *)(param_2 + 4)) * 4);
    *(ulonglong *)(param_2 + 4) = uVar5;
  }
  else if ((uVar5 != uVar3) && (uVar5 < uVar3)) {
    *(ulonglong *)(param_2 + 4) = uVar5;
  }
  *(undefined4 *)(*(longlong *)puVar1 + uVar3 * 4) = 8;
  *(undefined4 *)(*(longlong *)puVar1 + 4 + uVar3 * 4) = 9;
  uVar3 = *(ulonglong *)(param_2 + 4);
  uVar5 = uVar3 + 6;
  if (uVar3 < uVar5) {
    if (*(ulonglong *)(param_2 + 6) < uVar5) {
      lVar6 = qvector_reserve(puVar1,*(longlong *)puVar1,uVar5,4);
      *(longlong *)puVar1 = lVar6;
    }
    memset((void *)(*(longlong *)puVar1 + *(longlong *)(param_2 + 4) * 4),0,
           (uVar5 - *(longlong *)(param_2 + 4)) * 4);
LAB_13000dbb3:
    *(ulonglong *)(param_2 + 4) = uVar5;
  }
  else if ((uVar5 != uVar3) && (uVar5 < uVar3)) goto LAB_13000dbb3;
  *(undefined4 *)(*(longlong *)puVar1 + uVar3 * 4) = 0x12;
  *(undefined4 *)(*(longlong *)puVar1 + 4 + uVar3 * 4) = 0x13;
  *(undefined4 *)(*(longlong *)puVar1 + 8 + uVar3 * 4) = 0x14;
  *(undefined4 *)(*(longlong *)puVar1 + 0xc + uVar3 * 4) = 0x15;
  *(undefined4 *)(*(longlong *)puVar1 + 0x10 + uVar3 * 4) = 0x16;
  *(undefined4 *)(*(longlong *)puVar1 + 0x14 + uVar3 * 4) = 0x17;
  if (*(longlong *)(param_2 + 8) != 0) {
    param_2[10] = 0;
    param_2[0xb] = 0;
    qfree();
    param_2[8] = 0;
    param_2[9] = 0;
    param_2[0xc] = 0;
    param_2[0xd] = 0;
  }
  uVar3 = *(ulonglong *)(param_2 + 10);
  uVar5 = uVar3 + 8;
  if (uVar3 < uVar5) {
    if (*(ulonglong *)(param_2 + 0xc) < uVar5) {
      lVar7 = qvector_reserve(param_2 + 8,0,uVar5,4);
      *(longlong *)(param_2 + 8) = lVar7;
    }
    memset((void *)(lVar7 + *(longlong *)(param_2 + 10) * 4),0,
           (uVar5 - *(longlong *)(param_2 + 10)) * 4);
LAB_13000dc7a:
    *(ulonglong *)(param_2 + 10) = uVar5;
  }
  else if ((uVar5 != uVar3) && (uVar5 < uVar3)) goto LAB_13000dc7a;
  puVar1 = param_2 + 8;
  *(undefined4 *)(*(longlong *)puVar1 + uVar3 * 4) = 0x2a;
  *(undefined4 *)(*(longlong *)(param_2 + 8) + 4 + uVar3 * 4) = 0x2b;
  *(undefined4 *)(*(longlong *)(param_2 + 8) + 8 + uVar3 * 4) = 0x2c;
  *(undefined4 *)(*(longlong *)(param_2 + 8) + 0xc + uVar3 * 4) = 0x2d;
  *(undefined4 *)(*(longlong *)(param_2 + 8) + 0x10 + uVar3 * 4) = 0x2e;
  *(undefined4 *)(*(longlong *)(param_2 + 8) + 0x14 + uVar3 * 4) = 0x2f;
  *(undefined4 *)(*(longlong *)(param_2 + 8) + 0x18 + uVar3 * 4) = 0x30;
  *(undefined4 *)(*(longlong *)(param_2 + 8) + 0x1c + uVar3 * 4) = 0x31;
  uVar3 = *(ulonglong *)(param_2 + 10);
  uVar5 = uVar3 + 2;
  if (uVar3 < uVar5) {
    if (*(ulonglong *)(param_2 + 0xc) < uVar5) {
      lVar7 = qvector_reserve(puVar1,*(longlong *)puVar1,uVar5,4);
      *(longlong *)puVar1 = lVar7;
    }
    memset((void *)(*(longlong *)puVar1 + *(longlong *)(param_2 + 10) * 4),0,
           (uVar5 - *(longlong *)(param_2 + 10)) * 4);
    *(ulonglong *)(param_2 + 10) = uVar5;
  }
  else if ((uVar5 != uVar3) && (uVar5 < uVar3)) {
    *(ulonglong *)(param_2 + 10) = uVar5;
  }
  *(undefined4 *)(*(longlong *)puVar1 + uVar3 * 4) = 0x28;
  *(undefined4 *)(*(longlong *)puVar1 + 4 + uVar3 * 4) = 0x29;
  uVar3 = *(ulonglong *)(param_2 + 10);
  uVar5 = uVar3 + 6;
  if (uVar3 < uVar5) {
    if (*(ulonglong *)(param_2 + 0xc) < uVar5) {
      lVar7 = qvector_reserve(puVar1,*(longlong *)puVar1,uVar5,4);
      *(longlong *)puVar1 = lVar7;
    }
    memset((void *)(*(longlong *)puVar1 + *(longlong *)(param_2 + 10) * 4),0,
           (uVar5 - *(longlong *)(param_2 + 10)) * 4);
  }
  else if ((uVar5 == uVar3) || (uVar3 <= uVar5)) goto LAB_13000ddb2;
  *(ulonglong *)(param_2 + 10) = uVar5;
LAB_13000ddb2:
  *(undefined4 *)(*(longlong *)puVar1 + uVar3 * 4) = 0x32;
  *(undefined4 *)(*(longlong *)puVar1 + 4 + uVar3 * 4) = 0x33;
  *(undefined4 *)(*(longlong *)puVar1 + 8 + uVar3 * 4) = 0x34;
  *(undefined4 *)(*(longlong *)puVar1 + 0xc + uVar3 * 4) = 0x35;
  *(undefined4 *)(*(longlong *)puVar1 + 0x10 + uVar3 * 4) = 0x36;
  *(undefined4 *)(*(longlong *)puVar1 + 0x14 + uVar3 * 4) = 0x37;
  param_2[1] = param_2[10] + param_2[4];
  *param_2 = 2;
  return CONCAT71((uint7)(uint3)(param_2[10] + param_2[4] >> 8),1);
}

