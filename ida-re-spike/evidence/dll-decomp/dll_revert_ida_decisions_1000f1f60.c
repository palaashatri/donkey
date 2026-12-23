// requested: revert_ida_decisions
// resolved: revert_ida_decisions @ 1000f1f60


void revert_ida_decisions(undefined8 param_1,ulonglong param_2)

{
  uint uVar1;
  ulonglong uVar2;
  
                    /* 0xf1f60  1576  revert_ida_decisions */
  uVar2 = get_problem(0xd,param_1);
  while (uVar2 < param_2) {
    forget_problem(0xd,uVar2);
    uVar1 = get_flags_ex(uVar2,4);
    if ((uVar1 & 0x600) == 0x400) {
      del_items(uVar2,0,1,0);
    }
    uVar2 = get_problem(0xd,param_1);
  }
  uVar2 = get_problem(0xe,param_1);
  while (uVar2 < param_2) {
    forget_problem(0xe,uVar2);
    uVar2 = get_problem(0xe,param_1);
  }
  return;
}

