// requested: set_refinfo_ex
// resolved: set_refinfo_ex @ 1000c40c0


undefined8 set_refinfo_ex(undefined8 param_1,uint param_2,longlong *param_3)

{
  undefined8 *puVar1;
  undefined4 uVar2;
  longlong lVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  
                    /* 0xc40c0  1673  set_refinfo_ex */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_3 == (longlong *)0x0) {
    return 0;
  }
  uVar5 = *(uint *)(param_3 + 3);
  if ((uVar5 & 0x40) == 0) {
    uVar4 = uVar5 & 0x4f;
    if ((uVar5 & 0x40) == 0) {
      if ((((uVar4 == 1) || (uVar4 == 2)) || (uVar4 == 9)) || (uVar4 == 10))
      goto code_r0x0001000c3844;
    }
    else {
      lVar3 = get_custom_refinfo();
      if ((lVar3 != 0) && ((*(byte *)(lVar3 + 0x18) & 1) != 0)) goto code_r0x0001000c3844;
    }
    if (*param_3 == -1) {
      return 0;
    }
  }
code_r0x0001000c3844:
  param_2 = param_2 & 0xf;
  if (param_2 == 0xf) {
    uVar5 = 0;
    do {
      uVar4 = uVar5 & 0xf;
      if (uVar4 < 3) {
        iVar6 = 9;
        if ((uVar5 & 0x80) != 0) {
          iVar6 = 0xc;
        }
      }
      else if (uVar4 - 6 < 2) {
        iVar6 = ((uVar5 & 0x80 | 0x840) >> 6) - 6;
      }
      else {
        iVar6 = 0x12;
        if ((uVar5 & 0x80) != 0) {
          iVar6 = 0x15;
        }
      }
      FUN_1000c0ef0(*puVar1,param_1,iVar6 + uVar4,param_3);
      uVar5 = uVar5 + 1;
    } while ((int)uVar5 < 3);
    return 1;
  }
  if (param_2 < 9) {
    uVar2 = func_0x0001000c1b00(param_2);
    FUN_1000c0ef0(*puVar1,param_1,uVar2,param_3);
    return 1;
  }
  return 0;
}

