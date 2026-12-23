// requested: btoa_width
// resolved: btoa_width @ 1000aa7a0


longlong btoa_width(uint param_1,ulonglong param_2,int param_3)

{
  int iVar1;
  uint uVar2;
  undefined4 uVar3;
  longlong lVar4;
  longlong lVar5;
  ulonglong uVar6;
  bool bVar7;
  
                    /* 0xaa7a0  112  btoa_width */
  if ((int)param_1 < 0) {
    return 0;
  }
  if (((((uint)param_2 & 0x600) == 0x400) &&
      (((param_2 & 0xf0000000) - 0x40000000 & 0xffffffffafffffff) == 0)) &&
     ((param_2 & 0xf0000000) != 0x50000000)) {
code_r0x0001000aa90c:
    iVar1 = *(int *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x114);
    if (iVar1 != 0) {
      return (longlong)(iVar1 + 5);
    }
    if ((longlong)(int)param_1 == *(longlong *)(lRam0000000101fddb40 + 0x3f8)) {
      return 0x1c;
    }
    return (longlong)*(char *)((ulonglong)(param_1 >> 2) + 0x400 + lRam0000000101fddb40);
  }
  uVar6 = param_2 >> 4;
  if (param_3 == 0) {
    uVar6 = param_2;
  }
  uVar2 = (uint)uVar6 & 0xf00000;
  if (uVar2 < 0x300001) {
    if (uVar2 == 0x300000) {
      return (longlong)
             (int)((2 - (uint)((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x10) != 0)) + param_1);
    }
    if ((uVar6 & 0xe00000) == 0) {
      uVar2 = *(uint *)(lRam0000000101fddb40 + 0x410) & 0xe00;
      if (uVar2 < 0x601) {
        if ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x800) == 0) {
          if (uVar2 != 0x400) {
            lVar5 = 2;
            goto code_r0x0001000aa859;
          }
        }
        else if (uVar2 != 0x400) {
          lVar5 = 0;
          goto code_r0x0001000aa859;
        }
      }
      else if (uVar2 != 0x800) {
        lVar5 = 0;
        if (uVar2 == 0xa00) {
          return 7;
        }
        goto code_r0x0001000aa859;
      }
    }
    else {
      if (uVar2 != 0x200000) {
        return 0;
      }
      uVar2 = *(uint *)(lRam0000000101fddb40 + 0x410) & 0x3000;
      if ((uVar2 != 0x1000) && (lVar5 = 0, uVar2 != 0x2000)) goto code_r0x0001000aa859;
    }
  }
  else if (uVar2 == 0x600000) {
    uVar2 = *(uint *)(lRam0000000101fddb40 + 0x410) & 0xe0000;
    if (uVar2 != 0) {
      if (uVar2 != 0x20000) {
        if (uVar2 == 0x40000) goto code_r0x0001000aa854;
        if (uVar2 != 0x60000) {
          bVar7 = uVar2 == 0x80000;
          goto code_r0x0001000aa9dd;
        }
      }
code_r0x0001000aa9e3:
      lVar5 = 2;
      goto code_r0x0001000aa859;
    }
  }
  else {
    if (uVar2 != 0x700000) {
      if (uVar2 != 0xc00000) {
        return 0;
      }
      goto code_r0x0001000aa90c;
    }
    uVar2 = *(uint *)(lRam0000000101fddb40 + 0x410) & 0x1c000;
    if (uVar2 < 0x10001) {
      if (uVar2 == 0x10000) goto code_r0x0001000aa9e3;
      if (((*(uint *)(lRam0000000101fddb40 + 0x410) & 0x10000) != 0) || (uVar2 == 0x8000)) {
        lVar5 = 0;
        goto code_r0x0001000aa859;
      }
    }
    else if ((uVar2 - 0x14000 & 0xffffbfff) != 0) {
      bVar7 = uVar2 == 0x1c000;
code_r0x0001000aa9dd:
      lVar5 = 0;
      if (!bVar7) goto code_r0x0001000aa859;
      goto code_r0x0001000aa9e3;
    }
  }
code_r0x0001000aa854:
  lVar5 = 1;
code_r0x0001000aa859:
  uVar3 = func_0x00010007c980(uVar6,0);
  lVar4 = b2a_width(param_1,uVar3);
  return lVar4 + lVar5;
}

