// FUN_130011250 @ 130011250


undefined8 FUN_130011250(longlong *param_1,uint param_2,undefined8 param_3,undefined8 param_4)

{
  code *pcVar1;
  bool bVar2;
  char cVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  undefined8 uVar7;
  longlong lVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  undefined4 *puVar11;
  undefined4 *puVar12;
  uint uVar13;
  longlong lVar14;
  uint local_res8 [2];
  ulonglong local_res20;
  undefined8 local_60;
  longlong local_58;
  undefined8 uStack_50;
  undefined8 local_48;
  
  if ((*(byte *)(param_1 + 0xb) & 0xf0) == 0xc0) {
    uVar4 = *(uint *)((longlong)param_1 + 0x1c);
  }
  else {
    uVar4 = (uint)(*(byte *)(param_1 + 0xb) & 0xf0);
  }
  if (uVar4 < 0x11) {
    uVar4 = getinf(99);
  }
  uVar7 = FUN_130016b50(uVar4);
  if ((char)uVar7 != '\0') {
    uVar7 = FUN_130010bd0(param_1,param_2,param_3,param_4);
    return uVar7;
  }
  getinf(0x3b);
  puVar11 = (undefined4 *)*param_1;
  puVar12 = puVar11 + param_1[1] * 0x14;
  for (; puVar11 != puVar12; puVar11 = puVar11 + 0x14) {
    lVar8 = get_tinfo_size(0,*(undefined8 *)(puVar11 + 0x10),0);
    if (lVar8 == -1) {
      return 0xffffffffffffff00;
    }
    cleanup_argloc();
    *puVar11 = 1;
    *(longlong *)(puVar11 + 2) = lVar8;
  }
  local_60 = 0x20;
  local_48 = 0;
  local_58 = 0;
  uStack_50 = 0;
  if ((*(byte *)(param_1 + 0xb) & 0xf0) == 0xc0) {
    uVar4 = *(uint *)((longlong)param_1 + 0x1c);
  }
  else {
    uVar4 = (uint)(*(byte *)(param_1 + 0xb) & 0xf0);
  }
  if (uVar4 < 0x11) {
    uVar4 = getinf(99);
  }
  get_stkarg_area_info(&local_60,uVar4);
  uVar9 = param_1[1];
  local_res20 = 0;
  lVar8 = local_58;
  if (uVar9 != 0) {
    lVar14 = 0;
    do {
      puVar11 = (undefined4 *)(*param_1 + lVar14);
      uVar4 = puVar11[2];
      if ((*(byte *)(param_1 + 0xb) & 0xf0) == 0xc0) {
        uVar5 = *(uint *)((longlong)param_1 + 0x1c);
      }
      else {
        uVar5 = (uint)(*(byte *)(param_1 + 0xb) & 0xf0);
      }
      if (uVar5 < 0x11) {
        uVar5 = getinf(99);
      }
      local_res8[0] = 0;
      get_tinfo_size(local_res8,*(undefined8 *)(puVar11 + 0x10),0);
      uVar13 = local_res8[0];
      if ((local_res8[0] & local_res8[0] - 1) != 0) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0xb2a);
        }
        pcVar1 = (code *)swi(3);
        uVar7 = (*pcVar1)();
        return uVar7;
      }
      uVar6 = local_res8[0];
      if ((int)(param_2 * 2) < (int)local_res8[0]) {
        uVar6 = uVar5;
        if (uVar5 < 0x11) {
          uVar6 = getinf();
        }
        if (((uVar6 == 0xb0) || (uVar6 == 0x100)) ||
           (cVar3 = getinf_flag(0x43,0x200), cVar3 == '\0')) {
          uVar6 = param_2 * 2;
          goto LAB_13001142f;
        }
      }
      else {
LAB_13001142f:
        if ((int)uVar6 < (int)param_2) {
          if (uVar5 < 0x11) {
            uVar5 = getinf(99);
          }
          if (((uVar5 == 0xb0) || (uVar5 == 0x100)) || (cVar3 = getinf_flag(0x43,2), cVar3 != '\0'))
          goto LAB_130011572;
LAB_130011478:
          bVar2 = false;
        }
        else {
          if (uVar5 < 0x11) {
            uVar5 = getinf();
          }
          if (((uVar5 == 0xb0) || (uVar5 == 0x100)) || (cVar3 = getinf_flag(0x43,4), cVar3 == '\0'))
          goto LAB_130011478;
LAB_130011572:
          bVar2 = true;
        }
        uVar13 = param_2;
        if (bVar2) {
          uVar13 = uVar6;
        }
      }
      *puVar11 = 1;
      lVar14 = lVar14 + 0x50;
      uVar10 = (int)(uVar13 - 1) + lVar8 & (longlong)(int)~(uVar13 - 1);
      lVar8 = uVar4 + uVar10;
      *(ulonglong *)(puVar11 + 2) = uVar10;
      local_res20 = local_res20 + 1;
    } while (local_res20 < uVar9);
  }
  param_1[7] = lVar8;
  uVar9 = get_tinfo_property(param_1[4],2);
  uVar9 = uVar9 & 0xffffffffffffff3f;
  if ((char)uVar9 != '\x01') {
    *(undefined4 *)(param_1 + 5) = 1;
    uVar9 = (ulonglong)(int)~(param_2 - 1);
    param_1[6] = (int)(param_2 - 1) + lVar8 & uVar9;
  }
  return CONCAT71((int7)(uVar9 >> 8),1);
}

