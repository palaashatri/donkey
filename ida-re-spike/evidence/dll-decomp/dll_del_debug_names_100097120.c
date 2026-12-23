// requested: del_debug_names
// resolved: del_debug_names @ 100097120


void del_debug_names(ulonglong param_1,ulonglong param_2)

{
  longlong lVar1;
  undefined8 uVar2;
  char cVar3;
  longlong *plVar4;
  longlong *plVar5;
  undefined8 *puVar6;
  longlong *plVar7;
  longlong *plVar8;
  undefined1 auStackX_8 [8];
  
                    /* 0x97120  278  del_debug_names */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x698);
  if ((param_1 == 0) && (param_2 == 0xffffffffffffffff)) {
    puVar6 = *(undefined8 **)(lVar1 + 0x40);
    uVar2 = *puVar6;
    cVar3 = FUN_100087890(uVar2,puVar6,0x89);
    if (cVar3 != '\0') {
      FUN_100089e20(lVar1 + 0x40,uVar2,puVar6);
    }
    puVar6 = *(undefined8 **)(lVar1 + 0x50);
    uVar2 = *puVar6;
    cVar3 = FUN_100087580(uVar2,puVar6,0x86);
    if (cVar3 != '\0') {
      FUN_100089c20(lVar1 + 0x50,uVar2,puVar6);
    }
  }
  else if (param_1 < param_2) {
    plVar8 = *(longlong **)(lVar1 + 0x40);
    plVar7 = (longlong *)plVar8[1];
    if (*(char *)((longlong)plVar7 + 0x19) == '\0') {
      plVar4 = plVar7;
      plVar5 = plVar8;
      do {
        if ((ulonglong)plVar4[4] < param_1) {
          plVar4 = plVar4 + 2;
        }
        else {
          plVar5 = plVar4;
        }
        plVar4 = (longlong *)*plVar4;
      } while (*(char *)((longlong)plVar4 + 0x19) == '\0');
      do {
        if ((ulonglong)plVar7[4] < param_2) {
          plVar7 = plVar7 + 2;
        }
        else {
          plVar8 = plVar7;
        }
        plVar7 = (longlong *)*plVar7;
      } while (*(char *)((longlong)plVar7 + 0x19) == '\0');
      if (plVar5 != plVar8) {
        do {
          puVar6 = (undefined8 *)FUN_10008b570(lVar1,auStackX_8,plVar5);
          plVar5 = (longlong *)*puVar6;
        } while (plVar5 != plVar8);
        return;
      }
    }
  }
  return;
}

