// requested: reg_value_info_dstr
// resolved: reg_value_info_dstr @ 101604650


void reg_value_info_dstr(undefined8 param_1,undefined8 param_2)

{
  undefined8 uVar1;
  longlong alStack_28 [4];
  
                    /* 0x1604650  1537  reg_value_info_dstr */
  uVar1 = FUN_1015fde10(param_1,alStack_28);
  FUN_10004c400(param_2,uVar1);
  if (alStack_28[0] != 0) {
    alStack_28[1] = 0;
    qfree();
  }
  return;
}

