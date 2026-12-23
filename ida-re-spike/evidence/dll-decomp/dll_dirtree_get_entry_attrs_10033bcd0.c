// requested: dirtree_get_entry_attrs
// resolved: dirtree_get_entry_attrs @ 10033bcd0


void dirtree_get_entry_attrs(undefined8 param_1,undefined8 param_2)

{
  undefined8 uVar1;
  longlong alStack_28 [4];
  
                    /* 0x33bcd0  348  dirtree_get_entry_attrs */
  uVar1 = FUN_1003371d0(param_2,alStack_28);
  FUN_10004c400(param_1,uVar1);
  if (alStack_28[0] != 0) {
    alStack_28[1] = 0;
    func_0x0001003afc60();
  }
  return;
}

