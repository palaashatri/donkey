// requested: dirtree_resolve_path
// resolved: dirtree_resolve_path @ 10033c130


void dirtree_resolve_path(undefined8 *param_1,undefined8 param_2)

{
  undefined8 *puVar1;
  undefined1 auStack_18 [16];
  
                    /* 0x33c130  365  dirtree_resolve_path */
  puVar1 = (undefined8 *)FUN_10033a000(param_2,auStack_18);
  *param_1 = *puVar1;
  *(undefined1 *)(param_1 + 1) = *(undefined1 *)(puVar1 + 1);
  return;
}

