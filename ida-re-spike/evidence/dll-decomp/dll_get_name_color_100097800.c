// requested: get_name_color
// resolved: get_name_color @ 100097800


undefined4 get_name_color(longlong param_1,undefined8 param_2)

{
  undefined8 uVar1;
  char cVar2;
  uint uVar3;
  int iVar4;
  undefined4 uVar5;
  undefined8 uVar6;
  ulonglong uVar7;
  longlong lVar8;
  undefined4 uVar9;
  
                    /* 0x97800  696  get_name_color */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  cVar2 = FUN_1000835c0(uVar1,param_2);
  if (cVar2 == '\x01') {
    return 0x22;
  }
  if ((param_1 == -1) || (uVar3 = get_aflags(param_2), (uVar3 >> 0xe & 1) == 0)) {
code_r0x00010008ea0f:
    uVar7 = FUN_10006d8f0(uVar1,param_2,4);
    uVar3 = (uint)uVar7 & 0x600;
    if ((((uVar3 == 0x600) && ((uVar7 >> 0x1c & 1) != 0)) &&
        (lVar8 = FUN_10021b5c0(uVar1,param_2), lVar8 != 0)) && ((*(byte *)(lVar8 + 0x10) & 4) != 0))
    {
      return 0x18;
    }
    if (((uint)uVar7 & 0xc000) == 0x4000) {
      cVar2 = func_0x000100141490(param_2);
      if (cVar2 == '\0') goto code_r0x00010008ea8a;
      if (uVar3 == 0x600) {
        return 0x25;
      }
      uVar5 = 0x26;
      uVar9 = 7;
    }
    else {
      if (uVar3 == 0x600) {
        return 0x1a;
      }
      uVar5 = 0x24;
      uVar9 = 6;
    }
    if (uVar3 == 0x400) {
      uVar5 = uVar9;
    }
  }
  else {
    uVar6 = FUN_10021b5c0(uVar1,param_1);
    iVar4 = FUN_10021b630(uVar1,uVar6,param_2);
    if (iVar4 < 0) goto code_r0x00010008ea0f;
code_r0x00010008ea8a:
    uVar5 = 0x17;
  }
  return uVar5;
}

