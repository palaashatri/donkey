// requested: get_idasgn_path_by_short_name
// resolved: get_idasgn_path_by_short_name @ 100229d60


ulonglong get_idasgn_path_by_short_name(undefined8 *param_1,undefined8 param_2)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  byte bVar4;
  ulonglong in_RAX;
  longlong lVar5;
  undefined8 *puVar6;
  longlong lVar7;
  undefined8 *puStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x229d60  651  get_idasgn_path_by_short_name */
  if (param_1 == (undefined8 *)0x0) {
    return in_RAX & 0xffffffffffffff00;
  }
  puStack_28 = (undefined8 *)0x0;
  lStack_20 = 0;
  uStack_18 = 0;
  bVar4 = FUN_100227910(&puStack_28,param_2,&UNK_1019ae0e4,1);
  if (bVar4 != 0) {
    uVar1 = *param_1;
    uVar2 = param_1[1];
    uVar3 = param_1[2];
    *param_1 = *puStack_28;
    param_1[1] = puStack_28[1];
    param_1[2] = puStack_28[2];
    *puStack_28 = uVar1;
    puStack_28[1] = uVar2;
    puStack_28[2] = uVar3;
  }
  if (puStack_28 != (undefined8 *)0x0) {
    puVar6 = puStack_28;
    if (lStack_20 != 0) {
      lVar5 = 0;
      lVar7 = lStack_20;
      do {
        if (*(longlong *)(lVar5 + (longlong)puVar6) != 0) {
          *(undefined8 *)(lVar5 + 8 + (longlong)puVar6) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar5 + (longlong)puVar6) = 0;
          *(undefined8 *)(lVar5 + 0x10 + (longlong)puVar6) = 0;
          puVar6 = puStack_28;
        }
        lVar5 = lVar5 + 0x18;
        lVar7 = lVar7 + -1;
      } while (lVar7 != 0);
    }
    lStack_20 = 0;
    func_0x0001003afc60(puVar6);
  }
  return (ulonglong)bVar4;
}

