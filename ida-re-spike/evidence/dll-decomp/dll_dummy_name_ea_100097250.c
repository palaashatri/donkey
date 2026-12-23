// requested: dummy_name_ea
// resolved: dummy_name_ea @ 100097250


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void dummy_name_ea(longlong param_1)

{
  undefined8 uVar1;
  longlong *plVar2;
  char cVar3;
  undefined1 uVar4;
  int iVar5;
  longlong lVar6;
  longlong lVar7;
  undefined1 *puVar8;
  undefined1 auStack_498 [32];
  int *piStack_478;
  int iStack_468;
  undefined4 uStack_464;
  longlong lStack_460;
  longlong lStack_458;
  undefined4 auStack_450 [2];
  undefined1 auStack_448 [1024];
  ulonglong uStack_48;
  
                    /* 0x97250  377  dummy_name_ea */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_498;
  lVar6 = *(longlong *)(*plVar2 + 0x698);
  if ((param_1 != 0) &&
     ((cVar3 = FUN_1001da070(*plVar2,0x23), cVar3 == '\t' ||
      (param_1 = FUN_100095910(param_1), param_1 != 0)))) {
    uVar4 = FUN_1001da070(*plVar2,0x23);
    switch(uVar4) {
    case 0:
      piStack_478 = &iStack_468;
      iVar5 = qsscanf(param_1,*(longlong *)(lVar6 + 0x158) + 3,&lStack_458,&lStack_460);
      if (((0 < iVar5) && (*(char *)(iStack_468 + param_1) == '\0')) && (iVar5 == 2)) {
        FUN_1001da070(*plVar2,0xc);
      }
      break;
    case 1:
      piStack_478 = &iStack_468;
      qsscanf(param_1,*(longlong *)(lVar6 + 0x160) + 3,&lStack_458,&lStack_460);
      break;
    case 2:
    case 9:
      uVar1 = *(undefined8 *)(*plVar2 + 0x668);
      lVar7 = func_0x0001015f0dd8(param_1,0x5f);
      if (lVar7 != 0) {
        puVar8 = auStack_448;
        if (param_1 != lVar7) {
          func_0x0001015f0de4(auStack_448,param_1,lVar7 - param_1);
          puVar8 = auStack_448 + (lVar7 - param_1);
          param_1 = lVar7;
        }
        *puVar8 = 0;
        iVar5 = atos(&iStack_468,auStack_448);
        if (iVar5 == 2) {
          lStack_458 = FUN_1000835f0(uVar1,CONCAT44(uStack_464,iStack_468));
          if (param_1 + 1 != 0) {
            qsscanf(param_1 + 1,*(longlong *)(lVar6 + 0x1a0) + 3,&lStack_460,&iStack_468);
          }
        }
      }
      break;
    case 3:
    case 4:
    case 5:
      param_1 = func_0x0001015f0dd8(param_1,0x5f);
      if (param_1 == 0) break;
      param_1 = param_1 + 1;
    default:
      qsscanf(param_1,*(longlong *)(lVar6 + 0x1a0) + 3,&lStack_460,&iStack_468);
      break;
    case 10:
      iVar5 = qsscanf(param_1,&UNK_101993f54,auStack_450,&iStack_468);
      if (((0 < iVar5) && (*(char *)(iStack_468 + param_1) == '\0')) && (iVar5 == 1)) {
        lVar6 = netnode_altval(plVar2[0xf3],auStack_450[0],0x41);
        FUN_100074370(plVar2,lVar6 + -1);
      }
    }
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_498);
  return;
}

