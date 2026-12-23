// requested: create_std_modmerge_handlers2
// resolved: create_std_modmerge_handlers2 @ 1001319c0


void create_std_modmerge_handlers2
               (undefined8 *param_1,undefined4 param_2,longlong param_3,longlong param_4,
               longlong param_5)

{
  undefined8 uVar1;
  longlong lVar2;
  uint uVar3;
  char cVar4;
  longlong lVar5;
  uint uVar6;
  uint *puVar7;
  
                    /* 0x1319c0  242  create_std_modmerge_handlers2 */
  uVar1 = *(undefined8 *)(param_3 + 0x10);
  FUN_10012bc90();
  if (param_5 != 0) {
    if (*(int *)((longlong)param_1 + 0x24) != -2) {
      *(undefined4 *)((longlong)param_1 + 0x24) = 0xffffffff;
    }
    cVar4 = (**(code **)(*(longlong *)*param_1 + 8))((longlong *)*param_1,uVar1);
    if ((cVar4 != '\0') && (param_5 != 0)) {
      puVar7 = (uint *)(param_4 + 0xc);
      do {
        lVar2 = *(longlong *)(puVar7 + 1);
        uVar3 = puVar7[-1];
        uVar6 = *puVar7 | 0x4000;
        if (lVar2 != 0) {
          uVar6 = *puVar7;
        }
        lVar5 = FUN_10012e240(param_1,*(undefined8 *)(puVar7 + -3),uVar6);
        *(undefined4 *)(lVar5 + 0x90) = param_2;
        FUN_100127f40(lVar5,param_2,uVar1,(char)uVar3,uVar6,lVar2);
        puVar7 = puVar7 + 6;
        param_5 = param_5 + -1;
      } while (param_5 != 0);
    }
  }
  return;
}

