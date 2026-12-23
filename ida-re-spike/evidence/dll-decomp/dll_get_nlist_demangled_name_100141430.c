// requested: get_nlist_demangled_name
// resolved: get_nlist_demangled_name @ 100141430


longlong get_nlist_demangled_name
                   (ulonglong param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  longlong *plVar1;
  uint uVar2;
  undefined8 *puVar3;
  undefined8 uVar4;
  ulonglong uVar5;
  uint uVar6;
  longlong lVar7;
  longlong lVar8;
  undefined8 uVar9;
  undefined1 uVar10;
  
                    /* 0x141430  716  get_nlist_demangled_name */
  puVar3 = *(undefined8 **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6a0);
  FUN_10014c2c0(puVar3);
  if (param_1 < (ulonglong)((longlong)(puVar3[0x55] - puVar3[0x54]) >> 2)) {
    plVar1 = puVar3 + 0x2e;
    FUN_10015bfd0(plVar1);
    if (*(char *)(puVar3 + 0x48) == '\0') {
      FUN_10015ede0(plVar1);
      uVar4 = *puVar3;
      uVar9 = uVar4;
      func_0x0001015ee234(uVar4);
      uVar10 = 1;
      uVar2 = *(uint *)(puVar3 + 5);
      uVar6 = 0;
      if (uVar2 != 0) {
        lVar7 = 0;
        lVar8 = 0;
        do {
          if (*(longlong *)(lVar8 + puVar3[0xe]) != -1) {
            FUN_10015ecc0(plVar1,uVar6,
                          *(longlong *)
                           (puVar3[0x1a] + (ulonglong)*(uint *)(puVar3[0x1e] + lVar7) * 8) +
                          puVar3[0x14],param_4,uVar9,uVar10);
          }
          uVar6 = uVar6 + 1;
          lVar8 = lVar8 + 8;
          lVar7 = lVar7 + 4;
        } while (uVar6 < uVar2);
      }
      func_0x0001015ee244(uVar4);
    }
    uVar2 = *(uint *)(puVar3[0x38] + (ulonglong)*(uint *)(puVar3[0x54] + param_1 * 4) * 4);
    uVar5 = *(ulonglong *)(puVar3[0x34] + (ulonglong)uVar2 * 8);
    if (~uVar5 + *(longlong *)(puVar3[0x34] + (ulonglong)(uVar2 + 1) * 8) != 0) {
      return *plVar1 + uVar5;
    }
  }
  return 0;
}

