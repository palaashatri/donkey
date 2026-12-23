// requested: create_moddata_diff_source
// resolved: create_moddata_diff_source @ 1001e2070


undefined8 *
create_moddata_diff_source(undefined8 param_1,int param_2,undefined4 param_3,longlong param_4)

{
  longlong lVar1;
  undefined8 *puVar2;
  undefined8 uVar3;
  
                    /* 0x1e2070  228  create_moddata_diff_source */
  puVar2 = (undefined8 *)FUN_1015ef998(0x80);
  if (puVar2 == (undefined8 *)0x0) {
    puVar2 = (undefined8 *)0x0;
  }
  else {
    *(int *)(puVar2 + 1) = param_2;
    *(undefined4 *)((longlong)puVar2 + 0xc) = 0xffffffff;
    puVar2[2] = 0;
    puVar2[3] = 0xffffffffffffffff;
    puVar2[4] = param_1;
    *puVar2 = &UNK_1019aacc8;
    uVar3 = switch_dbctx((longlong)param_2);
    puVar2[5] = uVar3;
    puVar2[6] = 0xffffffffffffffff;
    puVar2[7] = 0;
    puVar2[8] = param_4;
    puVar2[9] = 0;
    lVar1 = *(longlong *)(param_4 + 0x10);
    puVar2[10] = 0;
    puVar2[0xb] = 0;
    puVar2[0xc] = 0;
    if (lVar1 != 0) {
      uVar3 = func_0x0001015f0e20(lVar1);
      FUN_10002b4d0(puVar2 + 10,lVar1,uVar3);
    }
    lVar1 = puVar2[8];
    puVar2[0xd] = *(undefined8 *)(lVar1 + 8);
    puVar2[0xe] = *(undefined8 *)(lVar1 + 0x18);
    puVar2[0xf] = *(undefined8 *)(lVar1 + 0x20);
    FUN_1001da6f0(puVar2,param_3);
  }
  return puVar2;
}

