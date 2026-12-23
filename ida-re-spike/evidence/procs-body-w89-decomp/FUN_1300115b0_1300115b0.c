// FUN_1300115b0 @ 1300115b0


ulonglong FUN_1300115b0(longlong param_1,longlong *param_2,undefined8 param_3,undefined8 param_4)

{
  bool bVar1;
  byte bVar2;
  uint uVar3;
  undefined4 uVar4;
  int iVar5;
  undefined7 extraout_var;
  undefined8 uVar6;
  ulonglong uVar7;
  ulonglong *puVar8;
  
  if ((*(byte *)(param_2 + 0xb) & 0xf0) == 0xc0) {
    uVar3 = *(uint *)((longlong)param_2 + 0x1c);
  }
  else {
    uVar3 = (uint)(*(byte *)(param_2 + 0xb) & 0xf0);
  }
  if (uVar3 < 0x11) {
    uVar3 = getinf(99);
  }
  if ((uVar3 == 0xb0) || (uVar3 == 0x100)) {
    bVar2 = getinf_flag(3,4);
    uVar7 = FUN_130011250(param_2,(uint)bVar2 * 4 + 4,param_3,param_4);
    return uVar7;
  }
  uVar7 = 0;
  puVar8 = (ulonglong *)(param_2 + 4);
  bVar1 = FUN_130012250(param_1,(undefined4 *)(param_2 + 5),puVar8,0);
  if (!bVar1) {
    return CONCAT71(extraout_var,bVar1);
  }
  bVar2 = 0;
  uVar4 = FUN_130023620(param_1);
  switch(uVar4) {
  case 1:
  case 5:
  case 7:
    uVar7 = FUN_13001e820(param_1,param_2,0x38,uVar7);
    return uVar7;
  case 2:
  case 6:
    uVar7 = FUN_13001e820(param_1,param_2,0x70,uVar7);
    return uVar7;
  case 3:
    bVar1 = FUN_13001e780(param_1,param_2 + 4);
    iVar5 = FUN_13001eb70(param_1,param_2,8,bVar1 + 3,0x2b);
    if (iVar5 != -1) {
      param_2[7] = (longlong)iVar5;
      return 1;
    }
    break;
  case 4:
  case 8:
    uVar7 = FUN_130011ba0(param_1,param_2,puVar8,uVar7);
    return uVar7;
  case 9:
    uVar6 = FUN_130011790(param_1,param_2,(undefined1 *)0x0);
    bVar2 = (byte)uVar6;
  }
  return (ulonglong)bVar2;
}

