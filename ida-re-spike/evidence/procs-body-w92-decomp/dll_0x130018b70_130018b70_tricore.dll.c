// requested: 0x130018b70
// resolved: FUN_130018b70 @ 130018b70


void FUN_130018b70(longlong *param_1)

{
  if ((byte)(*(byte *)((longlong)param_1 + 0x101) - 1) < 0x16) {
                    /* WARNING: Could not recover jumptable at 0x000130018b91. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(*param_1 + 0x110))
              (param_1,0x10,(&PTR_DAT_13001f7d0)[*(byte *)((longlong)param_1 + 0x101)]);
    return;
  }
                    /* WARNING: Could not recover jumptable at 0x000130018ba0. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*param_1 + 0x110))(param_1,0x10,0);
  return;
}

