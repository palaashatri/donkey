// requested: create_std_modmerge_handlers
// resolved: create_std_modmerge_handlers @ 100131830


void create_std_modmerge_handlers
               (undefined8 *param_1,undefined4 param_2,longlong param_3,longlong param_4,
               longlong param_5)

{
  undefined8 uVar1;
  uint uVar2;
  char cVar3;
  longlong lVar4;
  uint *puVar5;
  uint uVar6;
  undefined *puStack_a8;
  longlong lStack_a0;
  undefined **ppuStack_70;
  undefined1 auStack_68 [56];
  undefined8 uStack_30;
  
                    /* 0x131830  241  create_std_modmerge_handlers */
  uVar1 = *(undefined8 *)(param_3 + 0x10);
  FUN_10012bc90();
  if (param_5 != 0) {
    if (*(int *)((longlong)param_1 + 0x24) != -2) {
      *(undefined4 *)((longlong)param_1 + 0x24) = 0xffffffff;
    }
    cVar3 = (**(code **)(*(longlong *)*param_1 + 8))((longlong *)*param_1,uVar1);
    if ((cVar3 != '\0') && (param_5 != 0)) {
      puVar5 = (uint *)(param_4 + 0xc);
      do {
        ppuStack_70 = (undefined **)0x0;
        if (*(longlong *)(puVar5 + 1) != 0) {
          puStack_a8 = &UNK_10199bbd0;
          ppuStack_70 = &puStack_a8;
          lStack_a0 = *(longlong *)(puVar5 + 1);
        }
        uVar2 = puVar5[-1];
        uVar6 = *puVar5 | 0x4000;
        if (ppuStack_70 != (undefined **)0x0) {
          uVar6 = *puVar5;
        }
        lVar4 = FUN_10012e240(param_1,*(undefined8 *)(puVar5 + -3),uVar6);
        *(undefined4 *)(lVar4 + 0x90) = param_2;
        uStack_30 = 0;
        if (ppuStack_70 != (undefined **)0x0) {
          uStack_30 = (**(code **)*ppuStack_70)(ppuStack_70,auStack_68);
        }
        FUN_100128110(lVar4,param_2,uVar1,(char)uVar2,uVar6,auStack_68);
        if (ppuStack_70 != (undefined **)0x0) {
          (**(code **)(*ppuStack_70 + 0x20))(ppuStack_70,ppuStack_70 != &puStack_a8);
        }
        puVar5 = puVar5 + 6;
        param_5 = param_5 + -1;
      } while (param_5 != 0);
    }
  }
  return;
}

