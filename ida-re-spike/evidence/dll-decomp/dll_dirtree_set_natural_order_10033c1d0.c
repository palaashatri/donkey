// requested: dirtree_set_natural_order
// resolved: dirtree_set_natural_order @ 10033c1d0


undefined8 dirtree_set_natural_order(longlong *param_1,ulonglong param_2,ulonglong param_3)

{
  uint uVar1;
  longlong lVar2;
  uint uVar3;
  ulonglong uVar4;
  
  uVar4 = param_3 & 0xff;
  if ((ulonglong)param_1[7] <= param_2) {
    return 2;
  }
  lVar2 = param_2 * 0xc0 + param_1[6];
  uVar1 = *(uint *)(lVar2 + 0xb8);
  if ((char)param_3 == '\0') {
    uVar3 = uVar1;
    if ((uVar1 & 4) != 0) {
      *(uint *)(lVar2 + 0xb8) = uVar1 & 0xfffffffb;
      FUN_100197240(lVar2,param_2,param_3,uVar1);
      *(uint *)(lVar2 + 0xb8) = *(uint *)(lVar2 + 0xb8) | 1;
      uVar3 = *(uint *)(lVar2 + 0xb8);
    }
    (**(code **)(*param_1 + 0x98))(param_1,param_2,uVar1,uVar3);
    if ((uVar1 & 4) == 0) {
      return 0;
    }
    FUN_10006c370(0x5a,param_1[4],param_2,0);
    uVar4 = 0;
  }
  else {
    if ((uVar1 & 4) != 0) {
      return 0;
    }
    if ((*(byte *)(param_1[5] + 8) & 4) == 0) {
      return 9;
    }
    (**(code **)(*param_1 + 0xa0))();
    FUN_10033a1f0(lVar2);
    FUN_10006c370(0x5a,param_1[4],param_2,uVar4);
  }
  FUN_100336330(param_1,0x5a,param_2,uVar4);
  return 0;
}

