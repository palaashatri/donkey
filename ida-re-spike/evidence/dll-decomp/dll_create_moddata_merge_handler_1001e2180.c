// requested: create_moddata_merge_handler
// resolved: create_moddata_merge_handler @ 1001e2180


longlong create_moddata_merge_handler
                   (undefined8 *param_1,undefined4 param_2,longlong param_3,ulonglong param_4,
                   longlong param_5)

{
  longlong lVar1;
  char cVar2;
  longlong *plVar3;
  longlong lVar4;
  undefined8 *puVar5;
  undefined8 uVar6;
  ulonglong uVar7;
  int iVar8;
  longlong lVar9;
  undefined8 *puVar10;
  
                    /* 0x1e2180  229  create_moddata_merge_handler */
  if ((param_5 != 0) &&
     (cVar2 = (**(code **)(*(longlong *)*param_1 + 8))((longlong *)*param_1,param_5), cVar2 == '\0')
     ) {
    uVar7 = 0;
    if (param_4 != 0) {
      plVar3 = (longlong *)(param_3 + 0x30);
      do {
        if (((*(byte *)(plVar3 + 1) & 0xf) == 0) || (*plVar3 != 0)) goto code_r0x0001001e21f0;
        uVar7 = uVar7 + 1;
        plVar3 = plVar3 + 8;
      } while (uVar7 < param_4);
    }
    return 0;
  }
code_r0x0001001e21f0:
  lVar4 = FUN_1015ef998(0x98);
  if (lVar4 == 0) {
    lVar4 = 0;
  }
  else {
    lVar4 = FUN_100099aa0(lVar4,param_1,0);
  }
  *(undefined8 *)(lVar4 + 0x48) = 0;
  iVar8 = 0;
  if (0 < *(int *)(*(longlong *)(lVar4 + 8) + 0x1c)) {
    lVar9 = 0x10;
    puVar10 = (undefined8 *)(lVar4 + 0x38);
    do {
      puVar5 = (undefined8 *)FUN_1015ef998(0x80);
      if (puVar5 == (undefined8 *)0x0) {
        puVar5 = (undefined8 *)0x0;
      }
      else {
        lVar1 = *(longlong *)(lVar4 + 8);
        *(undefined4 *)(puVar5 + 1) = *(undefined4 *)(lVar9 + lVar1);
        *(undefined4 *)((longlong)puVar5 + 0xc) = 0xffffffff;
        puVar5[2] = 0;
        puVar5[3] = 0xffffffffffffffff;
        puVar5[4] = lVar1;
        *puVar5 = &UNK_1019aacc8;
        uVar6 = switch_dbctx();
        puVar5[5] = uVar6;
        puVar5[6] = 0xffffffffffffffff;
        puVar5[7] = 0;
        puVar5[8] = 0;
        puVar5[9] = 0;
        puVar5[10] = 0;
        puVar5[0xb] = 0;
        puVar5[0xc] = 0;
        if (param_5 != 0) {
          uVar6 = func_0x0001015f0e20(param_5);
          FUN_10002b4d0(puVar5 + 10,param_5,uVar6);
        }
        puVar5[0xd] = 0;
        puVar5[0xe] = param_3;
        puVar5[0xf] = param_4;
        FUN_1001da6f0(puVar5,param_2);
      }
      *puVar10 = puVar5;
      *(int *)((longlong)puVar5 + 0xc) = iVar8;
      iVar8 = iVar8 + 1;
      lVar9 = lVar9 + 4;
      puVar10 = puVar10 + 1;
    } while (iVar8 < *(int *)(*(longlong *)(lVar4 + 8) + 0x1c));
  }
  *(undefined4 *)(lVar4 + 0x90) = param_2;
  return lVar4;
}

