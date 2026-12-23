// requested: get_default_reftype
// resolved: get_default_reftype @ 1000c3ed0


ulonglong get_default_reftype(undefined8 param_1)

{
  longlong lVar1;
  int iVar2;
  uint uVar3;
  undefined8 uVar4;
  longlong lVar5;
  ulonglong uVar6;
  uint7 uVar7;
  ulonglong uVar8;
  
                    /* 0xc3ed0  571  get_default_reftype */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar4 = FUN_10006d8f0(lVar1,param_1,4);
  if (((uint)uVar4 & 0x600) == 0x400) {
    lVar5 = get_data_elsize(param_1,uVar4,0);
    iVar2 = nbits(param_1);
    iVar2 = iVar2 + 7 + (iVar2 + 7 >> 0x1f & 7U);
    uVar3 = iVar2 >> 3;
    uVar6 = (ulonglong)uVar3;
    uVar8 = (int)uVar3 * lVar5;
    uVar7 = (uint7)(uint3)(iVar2 >> 0xb);
    if (uVar8 == 1) {
      return CONCAT71(uVar7,10);
    }
    if (uVar8 == 2) {
      return CONCAT71(uVar7,1);
    }
    if (uVar8 < 5) {
      return CONCAT71(uVar7,2);
    }
    if (uVar8 < 9) goto code_r0x0001000c29ce;
  }
  lVar5 = FUN_10013ab00(lVar1 + 0x538,param_1);
  if (lVar5 == 0) {
    uVar6 = *(ulonglong *)(lVar1 + 0x10);
    if ((*(uint *)(uVar6 + 8) >> 0xd & 1) == 0) {
      return CONCAT71((int7)(uVar6 >> 8),((*(uint *)(uVar6 + 8) & 0x2002) != 0) + '\x01');
    }
  }
  else {
    uVar6 = 0;
    if (*(char *)(lVar5 + 0x2b) != '\x02') {
      return (ulonglong)(byte)((*(char *)(lVar5 + 0x2b) == '\x01') + 1);
    }
  }
code_r0x0001000c29ce:
  return CONCAT71((int7)(uVar6 >> 8),9);
}

