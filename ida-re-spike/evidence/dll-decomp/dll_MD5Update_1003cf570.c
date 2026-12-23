// requested: MD5Update
// resolved: MD5Update @ 1003cf570


/* WARNING: Possible PIC construction at 0x0001003cf5d6: Changing call to branch */
/* WARNING: Removing unreachable block (ram,0x0001003cf5db) */

void MD5Update(longlong param_1,undefined8 *param_2,ulonglong param_3)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined8 uVar4;
  uint uVar5;
  uint uVar6;
  ulonglong uVar7;
  
                    /* 0x3cf570  4  MD5Update */
  uVar6 = *(uint *)(param_1 + 0x10);
  uVar5 = uVar6 + (int)param_3 * 8;
  *(uint *)(param_1 + 0x10) = uVar5;
  if (uVar5 < uVar6) {
    *(int *)(param_1 + 0x14) = *(int *)(param_1 + 0x14) + 1;
  }
  *(int *)(param_1 + 0x14) = *(int *)(param_1 + 0x14) + (int)(param_3 >> 0x1d);
  uVar6 = uVar6 >> 3 & 0x3f;
  if (uVar6 == 0) {
    if (0x3f < param_3) {
      uVar7 = param_3 >> 6;
      param_3 = param_3 + uVar7 * -0x40;
      do {
        uVar4 = param_2[1];
        *(undefined8 *)(param_1 + 0x18) = *param_2;
        *(undefined8 *)(param_1 + 0x20) = uVar4;
        uVar4 = param_2[3];
        *(undefined8 *)(param_1 + 0x28) = param_2[2];
        *(undefined8 *)(param_1 + 0x30) = uVar4;
        uVar1 = *(undefined4 *)((longlong)param_2 + 0x24);
        uVar2 = *(undefined4 *)(param_2 + 5);
        uVar3 = *(undefined4 *)((longlong)param_2 + 0x2c);
        *(undefined4 *)(param_1 + 0x38) = *(undefined4 *)(param_2 + 4);
        *(undefined4 *)(param_1 + 0x3c) = uVar1;
        *(undefined4 *)(param_1 + 0x40) = uVar2;
        *(undefined4 *)(param_1 + 0x44) = uVar3;
        uVar1 = *(undefined4 *)((longlong)param_2 + 0x34);
        uVar2 = *(undefined4 *)(param_2 + 7);
        uVar3 = *(undefined4 *)((longlong)param_2 + 0x3c);
        *(undefined4 *)(param_1 + 0x48) = *(undefined4 *)(param_2 + 6);
        *(undefined4 *)(param_1 + 0x4c) = uVar1;
        *(undefined4 *)(param_1 + 0x50) = uVar2;
        *(undefined4 *)(param_1 + 0x54) = uVar3;
        MD5Transform(param_1,(undefined8 *)(param_1 + 0x18));
        param_2 = param_2 + 8;
        uVar7 = uVar7 - 1;
      } while (uVar7 != 0);
    }
    param_1 = param_1 + 0x18;
  }
  else {
    param_1 = (ulonglong)uVar6 + 0x18 + param_1;
    if (0x40 - uVar6 <= param_3) {
      param_3 = (ulonglong)(0x40 - uVar6);
    }
  }
                    /* WARNING: Could not recover jumptable at 0x0001015f0de4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  memcpy(param_1,param_2,param_3);
  return;
}

