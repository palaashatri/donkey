// requested: set_source_linnum
// resolved: set_source_linnum @ 1001e7ec0


void set_source_linnum(undefined8 param_1,longlong param_2)

{
  undefined8 uVar1;
  longlong alStackX_10 [3];
  
                    /* 0x1e7ec0  1685  set_source_linnum */
  set_abits(param_1,1);
  alStackX_10[0] = param_2 + 1;
  uVar1 = ea2node(param_1);
  netnode_supset(uVar1,9,alStackX_10,8,0x41);
  return;
}

