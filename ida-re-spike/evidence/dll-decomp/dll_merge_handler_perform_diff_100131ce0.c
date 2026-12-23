// requested: merge_handler_perform_diff
// resolved: merge_handler_perform_diff @ 100131ce0


void merge_handler_perform_diff(longlong param_1)

{
  longlong *plVar1;
  longlong *plVar2;
  longlong *plVar3;
  undefined8 uVar4;
  undefined8 uVar5;
  undefined8 uVar6;
  undefined8 *puVar7;
  undefined1 auStack_48 [16];
  longlong lStack_38;
  undefined8 uStack_30;
  
                    /* 0x131ce0  1127  merge_handler_perform_diff */
  plVar1 = *(longlong **)(param_1 + 0x38);
  plVar2 = *(longlong **)(param_1 + 0x40);
  plVar3 = *(longlong **)(param_1 + 0x48);
  (**(code **)(*plVar1 + 8))(plVar1);
  (**(code **)(*plVar2 + 8))(plVar2);
  if (plVar3 != (longlong *)0x0) {
    (**(code **)(*plVar3 + 8))(plVar3);
  }
  puVar7 = (undefined8 *)FUN_100161150(auStack_48,plVar3,plVar1,plVar2);
  *(undefined8 *)(param_1 + 0x50) = *puVar7;
  *(undefined8 *)(param_1 + 0x58) = puVar7[1];
  uVar4 = puVar7[2];
  puVar7[2] = 0;
  uVar5 = puVar7[3];
  puVar7[3] = 0;
  uVar6 = puVar7[4];
  puVar7[4] = 0;
  if (*(longlong *)(param_1 + 0x60) != 0) {
    *(undefined8 *)(param_1 + 0x68) = 0;
    func_0x0001003afc60();
    *(undefined8 *)(param_1 + 0x70) = 0;
  }
  *(undefined8 *)(param_1 + 0x60) = uVar4;
  *(undefined8 *)(param_1 + 0x68) = uVar5;
  *(undefined8 *)(param_1 + 0x70) = uVar6;
  if (lStack_38 != 0) {
    uStack_30 = 0;
    func_0x0001003afc60();
  }
  return;
}

