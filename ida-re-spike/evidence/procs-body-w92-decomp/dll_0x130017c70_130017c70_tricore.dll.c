// requested: 0x130017c70
// resolved: FUN_130017c70 @ 130017c70


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_130017c70(longlong param_1,longlong param_2,undefined8 param_3,uint param_4,
                       undefined *param_5,undefined8 param_6)

{
  byte bVar1;
  undefined1 uVar2;
  longlong lVar3;
  uint uVar4;
  int iVar5;
  ulonglong uVar6;
  undefined8 uVar7;
  longlong lVar8;
  longlong lVar9;
  undefined1 auStack_1d8 [32];
  undefined8 local_1b8 [3];
  ushort local_1a0;
  byte local_190 [5];
  undefined1 auStack_18b [3];
  longlong alStack_188 [3];
  byte abStack_170 [296];
  ulonglong local_48;
  
  uVar6 = DAT_1300270c0 ^ (ulonglong)auStack_1d8;
  lVar9 = (longlong)(int)param_4;
  if (5 < param_4) {
switchD_130017d45_caseD_3:
    return uVar6 & 0xffffffffffffff00;
  }
  local_48 = uVar6;
  FUN_1300144d0(local_1b8);
  uVar6 = decode_insn(local_1b8,param_3);
  if ((int)uVar6 < 1) goto switchD_130017d45_caseD_3;
  lVar3 = *(longlong *)(param_1 + 0x10);
  lVar8 = 0;
  if (((int)(uint)local_1a0 < *(int *)(lVar3 + 0x68)) ||
     (*(int *)(lVar3 + 0x6c) <= (int)(uint)local_1a0)) {
    uVar4 = 0;
  }
  else {
    uVar4 = *(uint *)(*(longlong *)(lVar3 + 0x70) + 8 +
                     (longlong)(int)((uint)local_1a0 - *(int *)(lVar3 + 0x68)) * 0x10);
  }
  lVar3 = lVar9 * 0x28;
  *(bool *)param_2 = (*(uint *)(&DAT_13001f6f0 + (ulonglong)param_4 * 4) & uVar4) != 0;
  uVar4 = local_190[lVar3 + 1] - 1;
  uVar6 = (ulonglong)uVar4;
  if (8 < uVar4) goto switchD_130017d45_caseD_3;
  uVar6 = (ulonglong)(int)uVar4;
  switch(uVar4) {
  case 0:
    if ((abStack_170[lVar3 + 1] & 3) == 0) {
      if ((abStack_170[lVar3 + 1] & 0x3c) == 0) {
        iVar5 = get_dtype_size(auStack_18b[lVar3 + 1]);
        if (iVar5 < 0x10) {
          uVar4 = 0x20;
          if (7 < iVar5) {
            uVar4 = 0x40;
          }
        }
        else {
          uVar4 = 0x80;
        }
      }
      else {
        uVar4 = 8;
      }
    }
    else {
      uVar4 = 0x10;
    }
    uVar6 = FUN_130017790(param_1,(longlong)(local_190 + lVar3),param_5,param_6);
    uVar6 = uVar6 & *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10);
    *(uint *)(param_2 + 0x34) = uVar4 >> 3;
    *(ulonglong *)(param_2 + 0x18) = uVar6;
    return CONCAT71((int7)(uVar6 >> 8),1);
  case 1:
  case 6:
    lVar9 = alStack_188[lVar9 * 5 + 1];
    break;
  default:
    goto switchD_130017d45_caseD_3;
  case 3:
    uVar6 = FUN_130017790(param_1,(longlong)(local_190 + lVar3),param_5,param_6);
    uVar6 = uVar6 & *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10);
    bVar1 = abStack_170[lVar3];
    *(ulonglong *)(param_2 + 8) = uVar6;
    if ((bVar1 & 0x26) != 0x20) goto LAB_130017ded;
    lVar9 = uVar6 + alStack_188[lVar9 * 5 + 1];
    break;
  case 4:
  case 8:
    lVar8 = alStack_188[lVar9 * 5];
    goto LAB_130017ded;
  }
  *(longlong *)(param_2 + 8) = lVar9;
LAB_130017ded:
  uVar2 = auStack_18b[lVar3];
  *(longlong *)(param_2 + 0x18) = lVar8;
  uVar7 = get_dtype_size(uVar2);
  *(int *)(param_2 + 0x34) = (int)uVar7;
  return CONCAT71((int7)((ulonglong)uVar7 >> 8),1);
}

