// requested: set_dummy_name
// resolved: set_dummy_name @ 100098630


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_dummy_name(undefined8 param_1,ulonglong param_2)

{
  longlong *plVar1;
  longlong *plVar2;
  char cVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  undefined8 uVar7;
  longlong lVar8;
  longlong *plVar9;
  longlong *plVar10;
  undefined1 auStack_c8 [32];
  undefined8 uStack_a8;
  undefined4 uStack_98;
  longlong alStack_90 [3];
  undefined1 auStack_78 [64];
  ulonglong uStack_38;
  
                    /* 0x98630  1622  set_dummy_name */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_c8;
  uStack_98 = 0;
  cVar3 = FUN_100070980(plVar2,param_2);
  if (((cVar3 != '\0') && (uVar4 = FUN_10006d8f0(plVar2,param_2,4), (uVar4 & 0x600) != 0x200)) &&
     ((uVar4 & 0xc000) != 0x8000)) {
    uVar7 = ea2node(param_2);
    lVar8 = netnode_get_name(uVar7,0);
    if (lVar8 < 1) {
      plVar1 = *(longlong **)(*(longlong *)(*plVar2 + 0x698) + 0x40);
      plVar9 = (longlong *)plVar1[1];
      cVar3 = *(char *)((longlong)plVar9 + 0x19);
      plVar10 = plVar1;
      while (cVar3 == '\0') {
        if ((ulonglong)plVar9[4] < param_2) {
          plVar9 = plVar9 + 2;
        }
        else {
          plVar10 = plVar9;
        }
        plVar9 = (longlong *)*plVar9;
        cVar3 = *(char *)((longlong)plVar9 + 0x19);
      }
      if (((*(char *)((longlong)plVar10 + 0x19) == '\0') && ((ulonglong)plVar10[4] <= param_2)) &&
         (plVar10 != plVar1)) {
        lVar8 = *(longlong *)(plVar10[5] + 8) + -1;
        if (*(longlong *)(plVar10[5] + 8) == 0) {
          lVar8 = 0;
        }
        param_2 = plVar10[4];
        if (0 < lVar8) goto code_r0x000100094a75;
      }
      uVar5 = get_aflags(param_2);
      if ((uVar5 >> 0xe & 1) != 0) {
        uVar7 = FUN_10021b5c0(plVar2,param_2);
        iVar6 = FUN_10021b630(plVar2,uVar7,param_1);
        if (iVar6 < 0) {
          alStack_90[0] = 0;
          alStack_90[1] = 0;
          alStack_90[2] = 0;
          uStack_98 = 1;
          uStack_a8 = 0;
          FUN_10008e150(*(undefined8 *)(lRam0000000101fddb40 + 0x668),alStack_90,param_2,0x40);
          FUN_100094aa0(plVar2,param_2,&UNK_10198f3cf,0x300);
          cVar3 = FUN_100094aa0(plVar2,param_2,alStack_90[0],0x100);
          if (cVar3 == '\0') {
            FUN_100094aa0(plVar2,param_2,alStack_90[0],0x300);
            qsnprintf(auStack_78,0x40,&UNK_101993ee0,param_2);
            FUN_100094aa0(plVar2,param_2,auStack_78,0x100);
          }
          if (alStack_90[0] != 0) {
            alStack_90[1] = 0;
            qfree();
          }
        }
      }
      if ((uVar4 & 0xc000) == 0) {
        FUN_1000771e0(plVar2,param_2,0x8000);
        FUN_10008a540(plVar2,param_2);
      }
    }
  }
code_r0x000100094a75:
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_c8);
  return;
}

