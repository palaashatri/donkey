// requested: 0x130018000
// resolved: FUN_130018000 @ 130018000


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130018000(longlong param_1,longlong param_2,undefined8 param_3,uint param_4,
                  undefined8 param_5,undefined8 param_6,undefined8 param_7)

{
  undefined1 uVar1;
  longlong lVar2;
  byte bVar3;
  ushort uVar4;
  int iVar5;
  uint uVar6;
  undefined4 uVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  longlong lVar10;
  longlong lVar11;
  undefined1 auStack_208 [32];
  undefined8 uStack_1e8;
  undefined8 uStack_1d8;
  undefined1 auStack_1c8 [24];
  ushort uStack_1b0;
  undefined1 auStack_19f [4];
  undefined1 uStack_19b;
  undefined2 uStack_19a;
  ulonglong auStack_198 [2];
  uint auStack_188 [2];
  char acStack_180 [296];
  ulonglong uStack_58;
  
  uStack_58 = _DAT_130052180 ^ (ulonglong)auStack_208;
  lVar11 = (longlong)(int)param_4;
  uStack_1d8 = param_7;
  if (4 < param_4) {
code_r0x000130018213:
    goto code_r0x000130018215;
  }
  func_0x0001300014d0(auStack_1c8);
  iVar5 = func_0x00013002bcbb(auStack_1c8,param_3);
  if (iVar5 < 1) goto code_r0x000130018213;
  lVar2 = *(longlong *)(param_1 + 0x10);
  uVar8 = 0;
  if (((int)(uint)uStack_1b0 < *(int *)(lVar2 + 0x68)) ||
     (*(int *)(lVar2 + 0x6c) <= (int)(uint)uStack_1b0)) {
    uVar6 = 0;
  }
  else {
    uVar6 = *(uint *)(*(longlong *)(lVar2 + 0x70) + 8 +
                     (longlong)(int)((uint)uStack_1b0 - *(int *)(lVar2 + 0x68)) * 0x10);
  }
  lVar2 = lVar11 * 0x28;
  *(bool *)param_2 = (*(uint *)(&UNK_130034978 + (ulonglong)param_4 * 4) & uVar6) != 0;
  switch(auStack_19f[lVar2]) {
  case 1:
    uStack_1e8 = param_7;
    uVar8 = FUN_130013a20(param_1,param_3,*(undefined2 *)(auStack_19f + lVar2 + 5),param_6);
    break;
  case 2:
  case 7:
    uVar9 = auStack_198[lVar11 * 5 + 1];
    goto code_r0x0001300181bb;
  case 3:
    uStack_1e8 = param_7;
    if (acStack_180[lVar2] == '\0') {
      uVar6 = auStack_188[lVar11 * 10];
      lVar11 = FUN_130013a20(param_1,param_3,auStack_188[lVar11 * 10] & 0x1f,param_6);
      uStack_1e8 = uStack_1d8;
      lVar10 = FUN_130013a20(param_1,param_3,uVar6 >> 5 & 0x1f,param_6);
      *(longlong *)(param_2 + 8) = lVar11 + lVar10;
      uVar9 = *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10) & lVar11 + lVar10;
    }
    else {
      uVar9 = FUN_130013a20(param_1,param_3,*(undefined2 *)(auStack_19f + lVar2 + 5),param_6);
    }
code_r0x0001300181bb:
    *(ulonglong *)(param_2 + 8) = uVar9;
    break;
  case 4:
    uStack_1e8 = param_7;
    lVar10 = FUN_130013a20(param_1,param_3,*(undefined2 *)(auStack_19f + lVar2 + 5),param_6);
    uVar9 = auStack_198[lVar11 * 5 + 1];
    *(ulonglong *)(param_2 + 8) = uVar9 + lVar10;
    *(ulonglong *)(param_2 + 8) =
         *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10) & uVar9 + lVar10;
    break;
  case 5:
    uVar8 = auStack_198[lVar11 * 5];
    break;
  default:
    goto code_r0x000130018213;
  }
  if (*(longlong *)(param_2 + 8) != -1) {
    lVar11 = func_0x00013002bcb5(auStack_19f[lVar2 + 4]);
    if (lVar11 == 1) {
      bVar3 = func_0x00013002bbef(*(undefined8 *)(param_2 + 8));
      uVar8 = (ulonglong)bVar3;
    }
    else if (lVar11 == 2) {
      uVar4 = func_0x00013002bb2f();
      uVar8 = (ulonglong)uVar4;
    }
    else {
      uVar6 = func_0x00013002bb35();
      uVar8 = (ulonglong)uVar6;
    }
  }
  uVar1 = auStack_19f[lVar2 + 4];
  *(ulonglong *)(param_2 + 0x18) = uVar8;
  uVar7 = func_0x00013002bcb5(uVar1);
  *(undefined4 *)(param_2 + 0x34) = uVar7;
code_r0x000130018215:
  FUN_13002c000(uStack_58 ^ (ulonglong)auStack_208);
  return;
}

