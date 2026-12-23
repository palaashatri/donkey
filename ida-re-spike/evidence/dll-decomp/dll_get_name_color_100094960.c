// requested: get_name_color
// resolved: get_name_color @ 100094960


undefined4 get_name_color(int param_1,undefined4 param_2)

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
  
                    /* 0x94960  695  get_name_color */
  uVar1 = *(undefined8 *)(lRam0000000101fc2c48 + 0x5a8);
  cVar2 = FUN_100080b10(uVar1,param_2);
  if (cVar2 == '\x01') {
    return 0x22;
  }
  if ((param_1 == -1) || (uVar3 = func_0x000100079bd0(param_2), (uVar3 >> 0xe & 1) == 0)) {
code_r0x00010008bc8b:
    uVar7 = FUN_10006bbf0(uVar1,param_2,4);
    uVar3 = (uint)uVar7 & 0x600;
    if ((((uVar3 == 0x600) && ((uVar7 >> 0x1c & 1) != 0)) &&
        (lVar8 = FUN_1002108e0(uVar1,param_2), lVar8 != 0)) && ((*(byte *)(lVar8 + 8) & 4) != 0)) {
      return 0x18;
    }
    if (((uint)uVar7 & 0xc000) == 0x4000) {
      cVar2 = func_0x0001001341b0(param_2);
      if (cVar2 == '\0') goto code_r0x00010008bd03;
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
    uVar6 = FUN_1002108e0(uVar1,param_1);
    iVar4 = FUN_100210950(uVar1,uVar6,param_2);
    if (iVar4 < 0) goto code_r0x00010008bc8b;
code_r0x00010008bd03:
    uVar5 = 0x17;
  }
  return uVar5;
}

