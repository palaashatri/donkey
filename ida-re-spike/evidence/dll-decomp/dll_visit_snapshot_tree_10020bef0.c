// requested: visit_snapshot_tree
// resolved: visit_snapshot_tree @ 10020bef0


ulonglong visit_snapshot_tree(longlong param_1,code *param_2,undefined8 param_3)

{
  undefined8 uVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  undefined8 *puVar4;
  
                    /* 0x20bef0  1877  visit_snapshot_tree */
  puVar4 = *(undefined8 **)(param_1 + 400);
  if (puVar4 == puVar4 + *(longlong *)(param_1 + 0x198)) {
    uVar2 = 0;
  }
  else {
    do {
      uVar1 = *puVar4;
      uVar2 = (*param_2)(uVar1,param_3);
      if ((int)uVar2 != 0) {
        return uVar2;
      }
      uVar3 = visit_snapshot_tree(uVar1,param_2,param_3);
      uVar2 = uVar3 & 0xffffffff;
      if ((int)uVar3 != 0) {
        return uVar3;
      }
      puVar4 = puVar4 + 1;
    } while (puVar4 != (undefined8 *)
                       (*(longlong *)(param_1 + 400) + *(longlong *)(param_1 + 0x198) * 8));
  }
  return uVar2;
}

