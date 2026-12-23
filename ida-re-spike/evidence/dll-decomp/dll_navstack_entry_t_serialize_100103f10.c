// requested: navstack_entry_t_serialize
// resolved: navstack_entry_t_serialize @ 100103f10


void navstack_entry_t_serialize(longlong *param_1,undefined4 *param_2)

{
  undefined4 *puVar1;
  undefined1 uVar2;
  ulonglong uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  longlong lVar7;
  ulonglong uVar8;
  
  FUN_100082a10(param_1,param_2 + 0xc);
  (**(code **)(**(longlong **)(param_2 + 10) + 0x60))(*(longlong **)(param_2 + 10),param_1);
  uVar2 = *(undefined1 *)(param_2 + 8);
  if ((ulonglong)param_1[2] < param_1[1] + 1U) {
    lVar7 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,1);
    *param_1 = lVar7;
  }
  *(undefined1 *)(param_1[1] + *param_1) = uVar2;
  param_1[1] = param_1[1] + 1;
  FUN_10004bdc0(param_1,param_2[6]);
  FUN_100101a00(param_1,*(undefined2 *)(param_2 + 7));
  FUN_100101a00(param_1,*(undefined2 *)((longlong)param_2 + 0x1e));
  if (param_2[8] != 1) {
    uVar3 = param_1[1];
    uVar8 = uVar3 + 0x18;
    if (uVar8 < uVar3) {
      uVar8 = 0x7fffffffffffffff;
    }
    FUN_10002c830(param_1,uVar8);
    lVar7 = *param_1;
    uVar4 = param_2[1];
    uVar5 = param_2[2];
    uVar6 = param_2[3];
    puVar1 = (undefined4 *)(lVar7 + uVar3);
    *puVar1 = *param_2;
    puVar1[1] = uVar4;
    puVar1[2] = uVar5;
    puVar1[3] = uVar6;
    *(undefined8 *)(lVar7 + 0x10 + uVar3) = *(undefined8 *)(param_2 + 4);
  }
  FUN_100082a10(param_1,param_2 + 0x12);
  return;
}

