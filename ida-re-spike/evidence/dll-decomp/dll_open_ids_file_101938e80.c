// requested: open_ids_file
// resolved: open_ids_file @ 101938e80


undefined4 open_ids_file(longlong param_1)

{
  undefined4 uVar1;
  longlong lStackX_8;
  longlong *plStackX_10;
  
                    /* 0x1938e80  1257  open_ids_file */
  if ((param_1 == 0) || (*(longlong *)(param_1 + 8) == 0)) {
    return 0xffffffff;
  }
  lStackX_8 = fopenRB();
  if (lStackX_8 == 0) {
    return 0xfffffffe;
  }
  plStackX_10 = &lStackX_8;
  uVar1 = read_ids_file(param_1,lStackX_8);
  qfclose(lStackX_8);
  return uVar1;
}

