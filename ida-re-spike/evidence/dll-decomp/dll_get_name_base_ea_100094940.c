// requested: get_name_base_ea
// resolved: get_name_base_ea @ 100094940


uint get_name_base_ea(undefined4 param_1,uint param_2)

{
  uint uVar1;
  uint uVar2;
  char cVar3;
  int iVar4;
  uint *puVar5;
  longlong lVar6;
  uint uVar7;
  undefined2 auStack_28 [2];
  undefined8 uStack_24;
  int iStack_1c;
  undefined8 uStack_18;
  
                    /* 0x94940  694  get_name_base_ea */
  lVar6 = *(longlong *)(lRam0000000101fc2c48 + 0x5a8);
  if (param_2 == 0xffffffff) {
    return 0xffffffff;
  }
  if (*(longlong *)(lVar6 + 0x280) == 0) {
    iVar4 = 0;
    iStack_1c = -1;
    auStack_28[0] = 0;
    uStack_24 = 0;
    uStack_18 = 0;
    cVar3 = func_0x00010009ab80(auStack_28,param_1);
    if ((cVar3 != '\0') && ((uStack_24 & 4) == 0)) {
      if ((uStack_24 & 1) == 0) {
        if (iStack_1c != -1) {
          iVar4 = sel2para(iStack_1c);
          iVar4 = iVar4 << 4;
        }
      }
      else {
        iVar4 = uStack_24._4_4_;
      }
      uVar7 = (int)uStack_18 + iVar4;
      if (((uint)uStack_24 & 2) != 0) {
        return uVar7;
      }
      puVar5 = (uint *)FUN_10007e740(lVar6,iStack_1c);
      if ((puVar5 != (uint *)0x0) &&
         ((lVar6 = FUN_10012d770(lVar6 + 0x4f0,param_2), lVar6 == 0 ||
          (puVar5[7] != *(uint *)(lVar6 + 0x1c))))) {
        uVar1 = puVar5[1];
        if (param_2 == uVar1) {
          return param_2 - 1;
        }
        uVar2 = *puVar5;
        if (uVar7 == uVar2) {
          return uVar7;
        }
        if (param_2 < uVar2) {
          return uVar2;
        }
        if (uVar1 <= param_2) {
          return uVar1 - 1;
        }
      }
    }
  }
  return param_2;
}

