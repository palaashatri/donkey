// requested: get_idasgn_header_by_short_name
// resolved: get_idasgn_header_by_short_name @ 100229c30


undefined8
get_idasgn_header_by_short_name(undefined8 *param_1,undefined8 *param_2,undefined8 param_3)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined *puVar7;
  char cVar8;
  undefined8 *puVar9;
  undefined *puVar10;
  undefined *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x229c30  650  get_idasgn_header_by_short_name */
  if ((param_1 != (undefined8 *)0x0) && (param_2 != (undefined8 *)0x0)) {
    puStack_28 = (undefined *)0x0;
    lStack_20 = 0;
    uStack_18 = 0;
    cVar8 = FUN_100227ce0(&puStack_28,param_3);
    puVar7 = puStack_28;
    if (cVar8 != '\0') {
      puVar10 = &UNK_10198c24b;
      if (lStack_20 != 0) {
        puVar10 = puStack_28;
      }
      puVar9 = (undefined8 *)FUN_10039f310(puVar10);
      if (puVar9 == (undefined8 *)0x0) {
        if (puVar7 != (undefined *)0x0) {
          func_0x0001003afc60(puVar7);
        }
        return 0;
      }
      uVar1 = puVar9[1];
      *param_1 = *puVar9;
      param_1[1] = uVar1;
      uVar4 = *(undefined4 *)((longlong)puVar9 + 0x14);
      uVar5 = *(undefined4 *)(puVar9 + 3);
      uVar6 = *(undefined4 *)((longlong)puVar9 + 0x1c);
      *(undefined4 *)(param_1 + 2) = *(undefined4 *)(puVar9 + 2);
      *(undefined4 *)((longlong)param_1 + 0x14) = uVar4;
      *(undefined4 *)(param_1 + 3) = uVar5;
      *(undefined4 *)((longlong)param_1 + 0x1c) = uVar6;
      param_1[4] = puVar9[4];
      *(undefined4 *)(param_1 + 5) = *(undefined4 *)(puVar9 + 5);
      *(undefined1 *)((longlong)param_1 + 0x2c) = *(undefined1 *)((longlong)puVar9 + 0x2c);
      uVar1 = *param_2;
      uVar2 = param_2[1];
      uVar3 = param_2[2];
      *param_2 = puVar9[7];
      param_2[1] = puVar9[8];
      param_2[2] = puVar9[9];
      puVar9[7] = uVar1;
      puVar9[8] = uVar2;
      puVar9[9] = uVar3;
      free_idasgn(puVar9);
      if (puVar7 != (undefined *)0x0) {
        func_0x0001003afc60(puVar7);
      }
      return 1;
    }
    if (puStack_28 != (undefined *)0x0) {
      func_0x0001003afc60();
    }
  }
  return 0;
}

