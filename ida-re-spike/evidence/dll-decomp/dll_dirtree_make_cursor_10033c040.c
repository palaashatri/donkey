// requested: dirtree_make_cursor
// resolved: dirtree_make_cursor @ 10033c040


void dirtree_make_cursor(undefined8 *param_1,undefined8 param_2)

{
  undefined8 uVar1;
  undefined8 *puVar2;
  undefined1 auStack_18 [16];
  
                    /* 0x33c040  359  dirtree_make_cursor */
  puVar2 = (undefined8 *)FUN_100337db0(param_2,auStack_18);
  uVar1 = puVar2[1];
  *param_1 = *puVar2;
  param_1[1] = uVar1;
  return;
}

