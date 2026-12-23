// requested: indexer_match_all_async
// resolved: indexer_match_all_async @ 1001509c0


/* WARNING: Removing unreachable block (ram,0x000100150a9a) */
/* WARNING: Removing unreachable block (ram,0x000100150aab) */
/* WARNING: Removing unreachable block (ram,0x000100150abd) */

void indexer_match_all_async
               (undefined8 param_1,undefined8 param_2,longlong param_3,undefined8 *param_4)

{
  int *piVar1;
  longlong *plVar2;
  undefined8 uVar3;
  undefined8 *puVar4;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined1 auStack_50 [56];
  undefined8 uStack_18;
  
                    /* 0x1509c0  944  indexer_match_all_async */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if (param_4[1] != 0) {
    LOCK();
    piVar1 = (int *)(param_4[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
  }
  uStack_60 = *param_4;
  uStack_58 = param_4[1];
  uVar3 = *(undefined8 *)(*plVar2 + 0x738);
  uStack_18 = 0;
  puVar4 = *(undefined8 **)(param_3 + 0x38);
  if (puVar4 != (undefined8 *)0x0) {
    uStack_18 = (**(code **)*puVar4)(puVar4,auStack_50);
  }
  FUN_10014fea0(uVar3,param_1,param_2,auStack_50,&uStack_60);
  return;
}

