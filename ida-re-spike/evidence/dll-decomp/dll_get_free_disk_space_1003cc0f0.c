// requested: get_free_disk_space
// resolved: get_free_disk_space @ 1003cc0f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_free_disk_space(undefined8 param_1)

{
  undefined1 auStack_148 [32];
  undefined1 auStack_128 [272];
  ulonglong uStack_18;
  
                    /* 0x3cc0f0  631  get_free_disk_space */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_148;
  qdirname(auStack_128,0x104,param_1);
  FUN_1003cbd80(auStack_128);
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_148);
  return;
}

