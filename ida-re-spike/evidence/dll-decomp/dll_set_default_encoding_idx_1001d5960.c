// requested: set_default_encoding_idx
// resolved: set_default_encoding_idx @ 1001d5960


undefined8 set_default_encoding_idx(int param_1,uint param_2)

{
  uint *puVar1;
  undefined8 *puVar2;
  int iVar3;
  undefined *puVar4;
  longlong lVar5;
  int iVar6;
  ulonglong uVar7;
  uint auStackX_18 [2];
  
                    /* 0x1d5960  1620  set_default_encoding_idx */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x618);
  uVar7 = (ulonglong)(int)param_2;
  iVar6 = 2;
  if (param_1 == 1) {
    lVar5 = 0;
  }
  else if (param_1 == 2) {
    lVar5 = 1;
  }
  else {
    if (param_1 != 4) {
      return 0;
    }
    lVar5 = 2;
  }
  if ((int)param_2 < 1) {
    return 0;
  }
  if ((ulonglong)puVar2[2] <= uVar7) {
    return 0;
  }
  auStackX_18[0] = param_2;
  if (*(longlong *)(puVar2[1] + 8 + uVar7 * 0x18) == 0) {
    puVar4 = &UNK_10198c24b;
code_r0x0001001d5085:
    iVar3 = _strnicmp(puVar4,&UNK_1019a4eb0,4);
    if (iVar3 == 0) {
      if (puVar4[4] == '1') {
        if (puVar4[5] == '6') goto code_r0x0001001d50c3;
      }
      else if ((puVar4[4] == '3') && (iVar6 = 4, puVar4[5] == '2')) goto code_r0x0001001d50c3;
    }
  }
  else {
    puVar4 = *(undefined **)(puVar2[1] + uVar7 * 0x18);
    if (puVar4 != (undefined *)0x0) goto code_r0x0001001d5085;
  }
  iVar6 = 1;
code_r0x0001001d50c3:
  if (iVar6 != param_1) {
    return 0;
  }
  if (param_2 != *(uint *)((longlong)puVar2 + lVar5 * 4 + 0x20)) {
    puVar1 = (uint *)((longlong)(puVar2 + 4) + lVar5 * 4);
    FUN_1001cfe70(puVar2 + 4,lVar5,puVar1,auStackX_18,0xb3);
    *puVar1 = auStackX_18[0];
    if (param_1 == 1) {
      FUN_1001d4660(*puVar2);
      func_0x00010002c4a0(*puVar2,0xffffffffffffffff,0);
    }
  }
  return 1;
}

