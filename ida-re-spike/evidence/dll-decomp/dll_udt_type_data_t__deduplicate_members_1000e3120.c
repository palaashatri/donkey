// requested: udt_type_data_t__deduplicate_members
// resolved: udt_type_data_t__deduplicate_members @ 1000e3120


undefined1 udt_type_data_t__deduplicate_members(longlong *param_1)

{
  longlong *plVar1;
  longlong *plVar2;
  char cVar3;
  longlong lVar4;
  undefined1 uVar5;
  undefined1 uVar6;
  longlong lVar7;
  longlong lStack_18;
  undefined8 uStack_10;
  
  uVar5 = 0;
                    /* 0xe3120  1811  udt_type_data_t__deduplicate_members */
  uVar6 = 0;
  lStack_18 = 0;
  uStack_10 = 0;
  lStack_18 = FUN_1015ef998(0x38);
  *(longlong *)lStack_18 = lStack_18;
  *(longlong *)(lStack_18 + 8) = lStack_18;
  *(longlong *)(lStack_18 + 0x10) = lStack_18;
  *(undefined2 *)(lStack_18 + 0x18) = 0x101;
  lVar4 = *param_1;
  lVar7 = param_1[1] * 0x90 + lVar4;
  if (lVar4 != lVar7) {
    do {
      if (1 < *(ulonglong *)(lVar4 + 0x18)) {
        cVar3 = FUN_1000d8990(lVar4 + 0x10,&lStack_18);
        uVar6 = uVar5;
        if (cVar3 != '\0') {
          uVar6 = 1;
          uVar5 = 1;
        }
      }
      lVar4 = lVar4 + 0x90;
    } while (lVar4 != lVar7);
  }
  cVar3 = *(char *)((longlong)*(longlong **)(lStack_18 + 8) + 0x19);
  plVar2 = *(longlong **)(lStack_18 + 8);
  while (cVar3 == '\0') {
    FUN_1000864a0(&lStack_18,&lStack_18,plVar2[2]);
    plVar1 = (longlong *)*plVar2;
    if (plVar2[4] != 0) {
      plVar2[5] = 0;
      qfree();
      plVar2[4] = 0;
      plVar2[6] = 0;
    }
    func_0x0001015ef9d4(plVar2,0x38);
    plVar2 = plVar1;
    cVar3 = *(char *)((longlong)plVar1 + 0x19);
  }
  func_0x0001015ef9d4(lStack_18,0x38);
  return uVar6;
}

