// requested: calc_stkvar_struc_offset
// resolved: calc_stkvar_struc_offset @ 100256930


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void calc_stkvar_struc_offset(longlong param_1,longlong param_2,int param_3)

{
  longlong lVar1;
  code *pcVar2;
  uint uVar3;
  longlong lVar4;
  undefined1 auStack_e8 [32];
  longlong lStack_c8;
  longlong lStack_c0;
  longlong alStack_b8 [16];
  ulonglong uStack_38;
  
                    /* 0x256930  143  calc_stkvar_struc_offset */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_e8;
  if ((param_1 != 0) && (param_3 != -1)) {
    lStack_c8 = FUN_10006d8f0(lVar1,*(undefined8 *)(param_2 + 0x10),0);
    lStack_c0 = param_2;
    lVar4 = FUN_1000b8b10(lVar1,alStack_b8,*(undefined8 *)(param_2 + 0x10),param_3);
    if (lVar4 != 0) {
      if ((*(uint *)(*(longlong *)(lVar1 + 0x10) + 8) & 0x400000) == 0) {
        uVar3 = 1;
      }
      else {
        uVar3 = FUN_10004bce0(0x3d);
        if (uVar3 == 0) {
          FUN_10004a6a0(&UNK_101995a58);
          pcVar2 = (code *)swi(3);
          (*pcVar2)();
          return;
        }
        if ((int)uVar3 < 1) {
          FUN_10004a6a0(&UNK_101995a98);
          pcVar2 = (code *)swi(3);
          (*pcVar2)();
          return;
        }
      }
      alStack_b8[0] = (ulonglong)uVar3 * alStack_b8[0];
      if (*(int *)(*(longlong *)(lVar1 + 0x18) + 0x18) != 8) {
        alStack_b8[0] = (longlong)(int)alStack_b8[0];
      }
      lVar4 = param_2 + (longlong)param_3 * 0x28;
      if ((*(longlong *)(param_2 + 0x38 + (longlong)param_3 * 0x28) + alStack_b8[0] == 0) ||
         (*(longlong *)(lVar4 + 0x30) + alStack_b8[0] == 0)) {
        alStack_b8[0] = -alStack_b8[0];
      }
      lStack_c8 = alStack_b8[0];
      FUN_1002506a0(lVar1,param_1,param_2,lVar4 + 0x28);
    }
  }
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_e8);
  return;
}

