// requested: dirtree_new_shadow_dirtree
// resolved: dirtree_new_shadow_dirtree @ 10033c080


undefined8 * dirtree_new_shadow_dirtree(longlong param_1)

{
  longlong *plVar1;
  undefined8 *puVar2;
  undefined8 *puVar3;
  undefined8 uVar4;
  longlong lVar5;
  longlong lVar6;
  longlong lVar7;
  longlong lVar8;
  longlong lStackX_8;
  undefined8 *puStackX_10;
  
  puStackX_10 = (undefined8 *)FUN_1015ef998(0x90);
  if (puStackX_10 == (undefined8 *)0x0) {
    puStackX_10 = (undefined8 *)0x0;
  }
  else {
    FUN_100194b90(puStackX_10,0,*(undefined8 *)(param_1 + 0x28));
    *puStackX_10 = &UNK_1019bf6a0;
  }
  FUN_10033b160(param_1,1,0);
  *(undefined1 *)((longlong)puStackX_10 + 0x6e) = 0;
  plVar1 = puStackX_10 + 6;
  if (*plVar1 != 0) {
    FUN_100197580(plVar1,0);
    func_0x0001003afc60(*plVar1);
    *plVar1 = 0;
    puStackX_10[8] = 0;
  }
  lStackX_8 = *(longlong *)(param_1 + 0x38);
  FUN_100339d50(plVar1,lStackX_8);
  if (lStackX_8 != 0) {
    lVar5 = 0;
    do {
      puVar3 = (undefined8 *)(*(longlong *)(param_1 + 0x30) + lVar5);
      puVar2 = (undefined8 *)(*plVar1 + lVar5);
      if (puVar2 != puVar3) {
        lVar6 = puVar3[1] + -1;
        if (puVar3[1] == 0) {
          lVar6 = 0;
        }
        if (lVar6 == 0) {
          puVar2[1] = 0;
        }
        else {
          FUN_10002b4d0(puVar2,*puVar3);
        }
      }
      lVar6 = *(longlong *)(param_1 + 0x30);
      lVar7 = *plVar1 + lVar5;
      uVar4 = 0;
      lVar8 = *(longlong *)(lVar6 + 0x20 + lVar5);
      if (lVar8 == 0) {
        lVar8 = 0;
      }
      else {
        uVar4 = qalloc_or_throw(lVar8 * 9);
        func_0x0001015f0de4(uVar4,*(undefined8 *)(lVar6 + 0x18 + lVar5),lVar8 * 9);
      }
      if (*(longlong *)(lVar7 + 0x18) != 0) {
        *(undefined8 *)(lVar7 + 0x20) = 0;
        func_0x0001003afc60();
      }
      *(undefined8 *)(lVar7 + 0x18) = uVar4;
      *(longlong *)(lVar7 + 0x20) = lVar8;
      *(longlong *)(lVar7 + 0x28) = lVar8;
      *(undefined8 *)(*plVar1 + 0xb0 + lVar5) =
           *(undefined8 *)(lVar5 + 0xb0 + *(longlong *)(param_1 + 0x30));
      *(undefined4 *)(*plVar1 + 0xb8 + lVar5) =
           *(undefined4 *)(lVar5 + 0xb8 + *(longlong *)(param_1 + 0x30));
      *(undefined4 *)(*plVar1 + 0xbc + lVar5) =
           *(undefined4 *)(lVar5 + 0xbc + *(longlong *)(param_1 + 0x30));
      lVar5 = lVar5 + 0xc0;
      lStackX_8 = lStackX_8 + -1;
    } while (lStackX_8 != 0);
  }
  puVar2 = (undefined8 *)FUN_1015ef998(8);
  if (puVar2 == (undefined8 *)0x0) {
    puVar2 = (undefined8 *)0x0;
  }
  else {
    *puVar2 = puStackX_10;
  }
  return puVar2;
}

