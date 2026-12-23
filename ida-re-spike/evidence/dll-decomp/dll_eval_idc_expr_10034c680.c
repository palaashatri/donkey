// requested: eval_idc_expr
// resolved: eval_idc_expr @ 10034c680


void eval_idc_expr(undefined1 *param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  undefined *puStack_18;
  undefined8 uStack_10;
  
                    /* 0x34c680  414  eval_idc_expr */
  if (param_1 != (undefined1 *)0x0) {
    free_idcv();
    *param_1 = 2;
    *(undefined8 *)(param_1 + 8) = 0;
  }
  puStack_18 = &UNK_1019bfc68;
  uStack_10 = param_2;
  eval_idc_snippet(param_1,param_3,param_4,&puStack_18);
  return;
}

