// requested: create_nodeval_merge_handlers
// resolved: create_nodeval_merge_handlers @ 1001313e0


void create_nodeval_merge_handlers
               (longlong *param_1,undefined8 *param_2,undefined4 param_3,undefined8 param_4,
               longlong param_5,longlong param_6,char param_7)

{
  uint uVar1;
  char cVar2;
  longlong lVar3;
  longlong lVar4;
  uint uVar5;
  uint *puVar6;
  undefined1 *puVar7;
  undefined *puStack_b0;
  longlong lStack_a8;
  undefined **ppuStack_78;
  undefined **ppuStack_70;
  undefined1 auStack_68 [56];
  undefined8 uStack_30;
  
                    /* 0x1313e0  234  create_nodeval_merge_handlers */
  if (((param_7 == '\0') ||
      (cVar2 = (**(code **)(*(longlong *)*param_2 + 8))((longlong *)*param_2,param_4), cVar2 != '\0'
      )) && (param_6 != 0)) {
    ppuStack_70 = &puStack_b0;
    puVar6 = (uint *)(param_5 + 0xc);
    do {
      ppuStack_78 = (undefined **)0x0;
      if (*(longlong *)(puVar6 + 1) != 0) {
        puStack_b0 = &UNK_10199bbd0;
        ppuStack_78 = &puStack_b0;
        lStack_a8 = *(longlong *)(puVar6 + 1);
      }
      uVar1 = puVar6[-1];
      uVar5 = *puVar6 | 0x4000;
      if (ppuStack_78 != (undefined **)0x0) {
        uVar5 = *puVar6;
      }
      lVar3 = FUN_10012e240(param_2,*(undefined8 *)(puVar6 + -3),uVar5);
      *(undefined4 *)(lVar3 + 0x90) = param_3;
      puVar7 = auStack_68;
      uStack_30 = 0;
      if (ppuStack_78 != (undefined **)0x0) {
        uStack_30 = (**(code **)*ppuStack_78)(ppuStack_78,auStack_68);
      }
      FUN_100128110(lVar3,param_3,param_4,(char)uVar1,uVar5,auStack_68,puVar7);
      if (ppuStack_78 != (undefined **)0x0) {
        (**(code **)(*ppuStack_78 + 0x20))(ppuStack_78,ppuStack_78 != &puStack_b0);
      }
      if (param_1 != (longlong *)0x0) {
        if ((ulonglong)param_1[2] < param_1[1] + 1U) {
          lVar4 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,8);
          *param_1 = lVar4;
        }
        *(longlong *)(*param_1 + param_1[1] * 8) = lVar3;
        param_1[1] = param_1[1] + 1;
      }
      puVar6 = puVar6 + 6;
      param_6 = param_6 + -1;
    } while (param_6 != 0);
  }
  return;
}

