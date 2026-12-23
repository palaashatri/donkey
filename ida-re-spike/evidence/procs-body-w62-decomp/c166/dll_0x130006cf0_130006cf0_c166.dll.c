// requested: 0x130006cf0
// resolved: FUN_130006cf0 @ 130006cf0


void FUN_130006cf0(undefined8 param_1)

{
  size_t _Size;
  void *local_58;
  size_t sStack_50;
  undefined8 local_48;
  undefined8 local_40;
  void *local_38;
  size_t sStack_30;
  size_t local_28;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  
  local_58 = (void *)0x0;
  sStack_50 = 0;
  local_48 = 0;
  local_58 = (void *)qvector_reserve(&local_58,0,0x13,1);
  sStack_50 = 0x13;
  memmove(local_58,"Processor specific",0x12);
  _Size = sStack_50;
  *(undefined1 *)((longlong)local_58 + 0x12) = 0;
  local_38 = (void *)0x0;
  sStack_30 = 0;
  local_28 = 0;
  local_40 = param_1;
  if (sStack_50 != 0) {
    local_38 = (void *)qalloc_or_throw(sStack_50);
    local_28 = _Size;
    memcpy(local_38,local_58,_Size);
    sStack_30 = _Size;
  }
  local_20 = 0xffffffff;
  local_1c = 2;
  local_18 = 3;
  if (local_58 != (void *)0x0) {
    sStack_50 = 0;
    qfree();
    local_58 = (void *)0x0;
    local_48 = 0;
  }
  if (*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) + 4) <
      DAT_13000e164) {
    FUN_1300072e0(&DAT_13000e164);
    if (DAT_13000e164 == -1) {
      atexit(FUN_1300083e0);
      _Init_thread_footer(&DAT_13000e164);
    }
  }
  create_std_modmerge_handlers(&local_40,DAT_13000e140,&PTR_PTR_13000e090,0,0);
  if (local_38 != (void *)0x0) {
    sStack_30 = 0;
    qfree();
  }
  return;
}

