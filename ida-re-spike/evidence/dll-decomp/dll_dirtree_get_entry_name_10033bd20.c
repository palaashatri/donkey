// requested: dirtree_get_entry_name
// resolved: dirtree_get_entry_name @ 10033bd20


ulonglong dirtree_get_entry_name(longlong param_1,longlong param_2,ulonglong *param_3)

{
  ulonglong uVar1;
  bool bVar2;
  
                    /* 0x33bd20  349  dirtree_get_entry_name */
  uVar1 = *param_3;
  if (uVar1 == 0xffffffffffffffff) {
    return (ulonglong)param_3 & 0xffffffffffffff00;
  }
  if ((char)param_3[1] == '\0') {
                    /* WARNING: Could not recover jumptable at 0x00010033bd7b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(longlong **)(param_2 + 0x28) + 8))
                      (*(longlong **)(param_2 + 0x28),param_1);
    return uVar1;
  }
  bVar2 = uVar1 < *(ulonglong *)(param_2 + 0x38);
  if ((bVar2) && (param_1 != 0)) {
    FUN_100049100(param_1,uVar1 * 0xc0 + *(longlong *)(param_2 + 0x30));
  }
  return (ulonglong)bVar2;
}

