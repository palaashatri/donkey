// requested: create_byfunc_merge_handler
// resolved: create_byfunc_merge_handler @ 1002232f0


undefined8 create_byfunc_merge_handler(longlong *param_1,undefined8 *param_2)

{
  longlong *plVar1;
  longlong lVar2;
  undefined8 *puVar3;
  undefined8 *puVar4;
  longlong lVar5;
  int iVar6;
  longlong alStack_48 [4];
  
                    /* 0x2232f0  214  create_byfunc_merge_handler */
  lVar2 = switch_dbctx((longlong)*(int *)(*param_1 + 0x10));
  plVar1 = *(longlong **)(lVar2 + 0x668);
  FUN_1002224b0(*(undefined8 *)(*plVar1 + 0x630));
  iVar6 = 0;
  lVar2 = (longlong)*(int *)(*(longlong *)(*plVar1 + 0x630) + 0x20);
  if (0 < lVar2) {
    lVar5 = 0;
    do {
      if ((ulonglong)(longlong)iVar6 < *(ulonglong *)(*(longlong *)(*plVar1 + 0x630) + 0x20)) {
        puVar3 = (undefined8 *)
                 FUN_10013ab00(plVar1 + 0xb1,
                               *(undefined8 *)
                                (*(longlong *)(*(longlong *)(*plVar1 + 0x630) + 0x18) + lVar5));
        if (puVar3 == (undefined8 *)0x0) {
code_r0x0001002233a0:
          if (puVar3 == (undefined8 *)0x0) goto code_r0x000100223450;
        }
        else if ((*(uint *)(puVar3 + 2) >> 0xf & 1) != 0) {
          puVar3 = (undefined8 *)FUN_10013ab00(plVar1 + 0xb1,puVar3[3]);
          goto code_r0x0001002233a0;
        }
        switch_dbctx((longlong)*(int *)(*param_1 + 0x10));
        alStack_48[0] = 0;
        alStack_48[1] = 0;
        alStack_48[2] = 0;
        puVar4 = (undefined8 *)FUN_10013ab00(plVar1 + 0xb1,*puVar3);
        if (puVar4 != (undefined8 *)0x0) {
          if ((*(uint *)(puVar4 + 2) >> 0xf & 1) != 0) {
            puVar4 = (undefined8 *)FUN_10013ab00(plVar1 + 0xb1,puVar4[3]);
            if (puVar4 == (undefined8 *)0x0) goto code_r0x00010022340e;
          }
          get_ea_name(alStack_48,*puVar4,0,0);
        }
code_r0x00010022340e:
        FUN_10002b590(alStack_48,&UNK_1019adc70,*puVar3);
        (**(code **)*param_2)(param_2,param_1);
        if (alStack_48[0] != 0) {
          alStack_48[1] = 0;
          func_0x0001003afc60();
        }
      }
code_r0x000100223450:
      iVar6 = iVar6 + 1;
      lVar5 = lVar5 + 0x10;
      lVar2 = lVar2 + -1;
    } while (lVar2 != 0);
  }
  return 0;
}

