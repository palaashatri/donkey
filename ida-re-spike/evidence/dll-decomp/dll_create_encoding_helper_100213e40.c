// requested: create_encoding_helper
// resolved: create_encoding_helper @ 100213e40


undefined8 * create_encoding_helper(int param_1,int param_2)

{
  int iVar1;
  undefined8 *puVar2;
  longlong lVar3;
  longlong lVar4;
  undefined *puVar5;
  bool bVar6;
  
                    /* 0x213e40  218  create_encoding_helper */
  puVar2 = (undefined8 *)FUN_1015ef998(0x28);
  if (puVar2 == (undefined8 *)0x0) {
    return (undefined8 *)0x0;
  }
  *puVar2 = &UNK_1019ad3b8;
  puVar2[1] = 0;
  puVar2[2] = 0;
  puVar2[3] = 0;
  puVar2[4] = 0;
  if (param_2 == 1) {
    *(undefined4 *)((longlong)puVar2 + 0x24) = 2;
  }
  bVar6 = false;
  if (param_1 < 0) {
    param_1 = func_0x0001001d5370();
    if (param_1 == 0) {
      param_1 = func_0x0001001d51e0(1);
    }
    bVar6 = param_1 < 0;
  }
  if (param_1 != 0 && !bVar6) {
    lVar3 = func_0x0001001d5310(param_1);
    iVar1 = FUN_1001d2520(lVar3);
    *(int *)(puVar2 + 4) = iVar1;
    if (iVar1 != 1) {
      if ((lVar3 == 0) || (lVar4 = func_0x0001015f0e20(lVar3), lVar4 == 0)) {
        puVar2[2] = 0;
      }
      else {
        FUN_10002b4d0(puVar2 + 1,lVar3,lVar4);
      }
      if (1 < *(int *)(puVar2 + 4)) {
        puVar5 = &UNK_10198c24b;
        if (puVar2[2] != 0) {
          puVar5 = (undefined *)puVar2[1];
        }
        lVar3 = func_0x0001015f0da8(puVar5,&UNK_1019ad3e0);
        if (lVar3 != 0) {
          *(uint *)((longlong)puVar2 + 0x24) = *(uint *)((longlong)puVar2 + 0x24) | 1;
        }
      }
    }
  }
  return puVar2;
}

