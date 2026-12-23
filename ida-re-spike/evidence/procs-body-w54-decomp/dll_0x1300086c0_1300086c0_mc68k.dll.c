// requested: 0x1300086c0
// resolved: FUN_1300086c0 @ 1300086c0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_1300086c0(longlong param_1,longlong param_2,undefined8 param_3,uint param_4,
                       undefined *param_5,undefined8 param_6)

{
  byte bVar1;
  longlong lVar2;
  uint uVar3;
  ulonglong uVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  undefined1 auStack_1d8 [32];
  undefined8 local_1b8 [3];
  ushort local_1a0;
  byte local_190 [5];
  byte bStack_18b;
  ushort uStack_18a;
  undefined8 auStack_188 [40];
  ulonglong local_48;
  
  uVar4 = DAT_1300160c0 ^ (ulonglong)auStack_1d8;
  if (param_4 < 5) {
    local_48 = uVar4;
    FUN_130004750(local_1b8);
    uVar4 = decode_insn(local_1b8,param_3);
    if (0 < (int)uVar4) {
      lVar2 = *(longlong *)(param_1 + 0x10);
      uVar5 = 0;
      if (((int)(uint)local_1a0 < *(int *)(lVar2 + 0x68)) ||
         (*(int *)(lVar2 + 0x6c) <= (int)(uint)local_1a0)) {
        uVar3 = 0;
      }
      else {
        uVar3 = *(uint *)(*(longlong *)(lVar2 + 0x70) + 8 +
                         (longlong)(int)((uint)local_1a0 - *(int *)(lVar2 + 0x68)) * 0x10);
      }
      uVar6 = 0xffffffffffffffff;
      lVar2 = (longlong)(int)param_4 * 0x28;
      *(bool *)param_2 = ((&DAT_13000f6c0)[param_4] & uVar3) != 0;
      uVar3 = local_190[lVar2 + 1] - 1;
      uVar4 = (ulonglong)uVar3;
      if (uVar3 < 0xc) {
        uVar4 = (ulonglong)(int)uVar3;
        switch(uVar3) {
        case 0:
          uVar5 = FUN_1300090d0(param_1,(uint)*(ushort *)(local_190 + lVar2 + 6),param_5,param_6);
          break;
        case 1:
        case 2:
        case 3:
        case 6:
          uVar6 = FUN_130008ba0(param_1,(longlong)(local_190 + lVar2),param_5,param_6);
          break;
        case 4:
          uVar5 = auStack_188[(longlong)(int)param_4 * 5];
          break;
        case 5:
          goto switchD_130008796_caseD_6;
        }
        bVar1 = local_190[lVar2 + 5];
        *(ulonglong *)(param_2 + 8) = uVar6;
        *(undefined8 *)(param_2 + 0x18) = uVar5;
        uVar5 = get_dtype_size(bVar1);
        *(int *)(param_2 + 0x34) = (int)uVar5;
        return CONCAT71((int7)((ulonglong)uVar5 >> 8),1);
      }
    }
  }
switchD_130008796_caseD_6:
  return uVar4 & 0xffffffffffffff00;
}

