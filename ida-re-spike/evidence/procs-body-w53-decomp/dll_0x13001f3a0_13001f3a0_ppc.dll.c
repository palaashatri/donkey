// requested: 0x13001f3a0
// resolved: FUN_13001f3a0 @ 13001f3a0


ulonglong FUN_13001f3a0(longlong param_1,longlong param_2,int *param_3,int param_4)

{
  ushort uVar1;
  int iVar2;
  longlong lVar3;
  bool bVar4;
  int iVar5;
  longlong lVar6;
  ulonglong uVar7;
  uint uVar8;
  uint uVar9;
  int iVar10;
  longlong lVar11;
  
  uVar1 = *(ushort *)(param_2 + 0x18);
  lVar11 = (longlong)param_4;
  if ((*(byte *)(param_2 + 0x1c) & 8) != 0) {
    if (((uVar1 == 0xd) && (iVar5 = func_0x000130031617(), iVar5 == 0x4e800021)) &&
       (*(longlong *)(param_2 + 0x38) != -5)) {
code_r0x00013001f43c:
      uVar8 = 0;
      if (0 < param_4) {
        lVar6 = 0;
        do {
          if (param_3[lVar6] == 0x118) {
            return (ulonglong)uVar8;
          }
          uVar8 = uVar8 + 1;
          lVar6 = lVar6 + 1;
        } while (lVar6 < lVar11);
      }
    }
    else {
      lVar6 = (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10);
      if (*(short *)(param_2 + 0x18) == 0xd) {
        lVar3 = *(longlong *)(param_2 + 0x38);
joined_r0x00013001f434:
        if ((lVar3 == lVar6) && (lVar6 != -1)) goto code_r0x00013001f43c;
      }
      else if (*(short *)(param_2 + 0x18) == 0xe) {
        lVar3 = *(longlong *)(param_2 + 0x88);
        goto joined_r0x00013001f434;
      }
      uVar8 = *(uint *)(param_1 + 0x120);
      iVar5 = 0;
      if ((uVar8 == 1) || ((uVar8 < 10 && ((0x314U >> (uVar8 & 0x1f) & 1) != 0)))) {
        bVar4 = true;
      }
      else {
        bVar4 = false;
      }
      iVar10 = -1;
      if (bVar4) {
        iVar10 = 2;
      }
      if (0 < param_4) {
        do {
          iVar2 = *param_3;
          if (((0x12 < iVar2 - 0xdU) && (iVar2 != 1)) && (iVar2 != iVar10)) {
            return 0xfffffffe;
          }
          iVar5 = iVar5 + 1;
          param_3 = param_3 + 1;
        } while (iVar5 < param_4);
      }
    }
    return 0xffffffff;
  }
  if (uVar1 < 0x4e3) {
    if (uVar1 == 0x4e2) goto code_r0x00013001f51c;
    switch(uVar1) {
    case 0x55:
    case 0x56:
    case 0x5a:
    case 0x5b:
    case 0x5e:
    case 0x5f:
    case 0x62:
    case 99:
    case 0x66:
    case 0x67:
    case 0x6b:
    case 0x6c:
    case 0x73:
    case 0x77:
    case 0x78:
    case 0xb5:
    case 0xb6:
    case 0xba:
    case 0xbb:
    case 0xbe:
    case 0xbf:
    case 0xc3:
    case 0xc4:
    case 200:
    case 0xc9:
    case 0xd1:
    case 0xd2:
      goto code_r0x00013001f51c;
    default:
      goto code_r0x00013001f540;
    case 0x124:
      uVar8 = 0x118;
      break;
    case 0x125:
      uVar8 = 0x119;
    }
  }
  else {
    if (((uVar1 != 0x4e3) && (uVar1 != 0x4f0)) && (uVar1 != 0x4f2)) goto code_r0x00013001f540;
code_r0x00013001f51c:
    uVar8 = (uint)*(ushort *)(param_2 + 0x56);
  }
  uVar9 = 0;
  if (0 < param_4) {
    lVar6 = 0;
    do {
      if (param_3[lVar6] == uVar8) {
        return (ulonglong)uVar9;
      }
      uVar9 = uVar9 + 1;
      lVar6 = lVar6 + 1;
    } while (lVar6 < lVar11);
  }
code_r0x00013001f540:
  uVar7 = func_0x000130031707(param_2,param_3,lVar11);
  return uVar7;
}

