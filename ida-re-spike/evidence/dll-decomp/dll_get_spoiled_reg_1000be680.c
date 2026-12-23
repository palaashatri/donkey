// requested: get_spoiled_reg
// resolved: get_spoiled_reg @ 1000be680


int get_spoiled_reg(longlong param_1,uint *param_2,ulonglong param_3)

{
  ushort uVar1;
  longlong lVar2;
  uint *puVar3;
  int iVar4;
  uint uVar5;
  ulonglong uVar6;
  uint uVar7;
  
                    /* 0xbe680  789  get_spoiled_reg */
  lVar2 = get_ph();
  uVar1 = *(ushort *)(param_1 + 0x18);
  if (((int)(uint)uVar1 < *(int *)(lVar2 + 0x68)) || (*(int *)(lVar2 + 0x6c) <= (int)(uint)uVar1)) {
    uVar7 = 0;
  }
  else {
    uVar7 = *(uint *)(*(longlong *)(lVar2 + 0x70) + 8 +
                     (longlong)(int)((uint)uVar1 - *(int *)(lVar2 + 0x68)) * 0x10);
  }
  uVar6 = 0;
  lVar2 = 0;
  do {
    if ((((*(char *)(lVar2 + 0x29 + param_1) == '\x01') && ((uint)uVar6 < 8)) &&
        ((*(uint *)(&UNK_101995a38 + uVar6 * 4) & uVar7) != 0)) && (iVar4 = 0, param_3 != 0)) {
      puVar3 = param_2;
      do {
        if ((uint)*(ushort *)(lVar2 + 0x2e + param_1) == *puVar3) {
          return iVar4;
        }
        iVar4 = iVar4 + 1;
        puVar3 = puVar3 + 1;
      } while ((ulonglong)(longlong)iVar4 < param_3);
    }
    uVar5 = (uint)uVar6 + 1;
    uVar6 = (ulonglong)uVar5;
    lVar2 = lVar2 + 0x28;
  } while ((int)uVar5 < 8);
  return -1;
}

