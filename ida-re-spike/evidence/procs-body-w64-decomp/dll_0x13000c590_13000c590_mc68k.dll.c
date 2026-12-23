// requested: 0x13000c590
// resolved: FUN_13000c590 @ 13000c590


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_13000c590(undefined **param_1)

{
  size_t sVar1;
  void *local_a8;
  size_t sStack_a0;
  undefined8 local_98;
  void *local_90;
  size_t sStack_88;
  undefined8 local_80;
  undefined **local_78;
  code *local_70;
  size_t sStack_68;
  size_t local_60;
  undefined4 local_58;
  undefined4 local_54;
  undefined4 local_50;
  undefined ***local_40;
  undefined **local_38;
  void *local_30;
  size_t sStack_28;
  size_t local_20;
  undefined4 local_18;
  undefined4 local_14;
  undefined4 local_10;
  
  local_a8 = (void *)0x0;
  sStack_a0 = 0;
  local_98 = 0;
  local_a8 = (void *)qvector_reserve(&local_a8,0,0x13,1);
  sStack_a0 = 0x13;
  memmove(local_a8,"Processor specific",0x12);
  sVar1 = sStack_a0;
  *(undefined1 *)((longlong)local_a8 + 0x12) = 0;
  local_30 = (void *)0x0;
  sStack_28 = 0;
  local_20 = 0;
  local_38 = param_1;
  if (sStack_a0 != 0) {
    local_30 = (void *)qalloc_or_throw(sStack_a0);
    local_20 = sVar1;
    memcpy(local_30,local_a8,sVar1);
    sStack_28 = sVar1;
  }
  local_18 = 0xffffffff;
  local_14 = 2;
  local_10 = 3;
  if (local_a8 != (void *)0x0) {
    sStack_a0 = 0;
    qfree();
    local_a8 = (void *)0x0;
    local_98 = 0;
  }
  local_90 = (void *)0x0;
  sStack_88 = 0;
  local_80 = 0;
  local_90 = (void *)qvector_reserve(&local_90,0,0x13,1);
  sStack_88 = 0x13;
  memmove(local_90,"Processor specific",0x12);
  sVar1 = sStack_88;
  *(undefined1 *)((longlong)local_90 + 0x12) = 0;
  local_70 = (void *)0x0;
  sStack_68 = 0;
  local_60 = 0;
  local_78 = param_1;
  if (sStack_88 != 0) {
    local_70 = (code *)qalloc_or_throw(sStack_88);
    local_60 = sVar1;
    memcpy(local_70,local_90,sVar1);
    sStack_68 = sVar1;
  }
  local_58 = 0xffffffff;
  local_54 = 2;
  local_50 = 3;
  if (local_90 != (void *)0x0) {
    sStack_88 = 0;
    qfree();
    local_90 = (void *)0x0;
    local_80 = 0;
  }
  if (*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4) <
      DAT_13001626c) {
    FUN_13000ce74(&DAT_13001626c);
    if (DAT_13001626c == -1) {
      PTR_s_mc68k_130016098 = s_mc68k_1300127ec;
      PTR_s___mc68k_1300160a0 = s___mc68k_130012628;
      PTR_PTR_1300160a8 = (undefined *)&PTR_s_analysis_unsigned_ops_130012660;
      _DAT_1300160b0 = 1;
      _DAT_1300160b8 = 0x100;
      PTR_PTR_130016090 = (undefined *)&PTR_FUN_1300127a0;
      atexit((_func_5014 *)&LAB_13000e0c0);
      _Init_thread_footer(&DAT_13001626c);
    }
  }
  create_std_modmerge_handlers(&local_78,DAT_130016230,&PTR_PTR_130016090,0,0);
  if (local_70 != (void *)0x0) {
    sStack_68 = 0;
    qfree();
  }
  local_14 = 0xffffffff;
  local_78 = &PTR_LAB_130012820;
  local_70 = FUN_13000c8d0;
  local_40 = &local_78;
  create_nodeval_merge_handler
            (&local_38,"number of the frame pointer register",DAT_130016230,"$ frame pointers",0x41,
             0x61c0,&local_78,1);
  if (local_30 != (void *)0x0) {
    sStack_28 = 0;
    qfree();
  }
  return;
}

