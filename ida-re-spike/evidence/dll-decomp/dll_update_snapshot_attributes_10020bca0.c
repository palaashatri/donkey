// requested: update_snapshot_attributes
// resolved: update_snapshot_attributes @ 10020bca0


undefined8
update_snapshot_attributes(longlong param_1,longlong *param_2,longlong *param_3,ulonglong param_4)

{
  undefined8 *puVar1;
  longlong lVar2;
  char cVar3;
  uint uVar4;
  undefined8 uVar5;
  undefined8 *puVar6;
  longlong lVar7;
  longlong lVar8;
  longlong lStack_48;
  longlong lStack_40;
  ulonglong uStack_38;
  
                    /* 0x20bca0  1841  update_snapshot_attributes */
  if (param_1 != 0) {
    lVar8 = 0;
    if (param_3 != (longlong *)0x0) {
      lVar8 = (longlong)param_3 + 10;
    }
    uVar5 = FUN_1003133a0(param_1,lVar8);
    return uVar5;
  }
  if (param_3 == (longlong *)0x0) {
    return 1;
  }
  lVar8 = *(longlong *)(lRam0000000101fddb40 + 0x5e8);
  if (((param_4 & 2) == 0) || (param_2 == (longlong *)0x0)) goto code_r0x00010020be66;
  lStack_48 = 0;
  lStack_40 = 0;
  uStack_38 = 0;
  if (*param_2 == *param_3) {
code_r0x00010020bde4:
    lVar2 = lStack_40;
    uVar5 = 0;
    lVar7 = 0;
    if (lStack_40 != 0) {
      lVar7 = lStack_40 * 8;
      uVar5 = qalloc_or_throw(lVar7);
      func_0x0001015f0de4(uVar5,lStack_48,lVar7);
      lVar7 = lVar2;
    }
    if (*(longlong *)(lVar8 + 0xd8) != 0) {
      *(undefined8 *)(lVar8 + 0xe0) = 0;
      func_0x0001003afc60();
    }
    *(undefined8 *)(lVar8 + 0xd8) = uVar5;
    *(longlong *)(lVar8 + 0xe0) = lVar7;
    *(longlong *)(lVar8 + 0xe8) = lVar7;
  }
  else {
    puVar6 = (undefined8 *)param_2[0x32];
    if (puVar6 != puVar6 + param_2[0x33]) {
      do {
        puVar1 = (undefined8 *)*puVar6;
        uVar5 = *puVar1;
        if (uStack_38 < lStack_40 + 1U) {
          lStack_48 = qvector_reserve(&lStack_48,lStack_48,lStack_40 + 1U,8);
        }
        *(undefined8 *)(lStack_48 + lStack_40 * 8) = uVar5;
        lStack_40 = lStack_40 + 1;
        cVar3 = FUN_100209ac0(puVar1,param_3,&lStack_48);
        if (cVar3 != '\0') break;
        if (lStack_40 != 0) {
          lStack_40 = lStack_40 + -1;
        }
        puVar6 = puVar6 + 1;
      } while (puVar6 != (undefined8 *)(param_2[0x32] + param_2[0x33] * 8));
      if (cVar3 != '\0') goto code_r0x00010020bde4;
    }
  }
  if (lStack_48 != 0) {
    lStack_40 = 0;
    func_0x0001003afc60(lStack_48);
  }
code_r0x00010020be66:
  if ((param_4 & 1) != 0) {
    qstrncpy(lVar8 + 0x58,(longlong)param_3 + 10,0x80);
  }
  if ((param_4 & 4) != 0) {
    if ((*(byte *)(param_3 + 1) & 1) == 0) {
      uVar4 = *(uint *)(lVar8 + 0x104) & 0xfffffffb;
    }
    else {
      uVar4 = *(uint *)(lVar8 + 0x104) | 4;
    }
    *(uint *)(lVar8 + 0x104) = uVar4;
  }
  return 1;
}

