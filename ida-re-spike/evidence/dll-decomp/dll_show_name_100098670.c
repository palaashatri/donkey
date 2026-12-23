// requested: show_name
// resolved: show_name @ 100098670


void show_name(undefined8 param_1)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  longlong lVar3;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined1 auStack_18 [16];
  
                    /* 0x98670  1716  show_name */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar2 = ea2node(param_1);
  lVar3 = netnode_get_name(uVar2,0);
  if (0 < lVar3) {
    FUN_10014cc30(*puVar1,param_1);
    FUN_100111790(2,1,param_1);
    uStack_28 = 1;
    uStack_20 = 0;
    FUN_1003aea00(auStack_18,&uStack_28,2);
    mark_builtin_widgets(&uStack_28,1);
  }
  return;
}

