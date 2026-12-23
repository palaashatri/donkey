// requested: del_extra_cmt
// resolved: del_extra_cmt @ 100213f50


undefined1 del_extra_cmt(undefined8 param_1,int param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  char cVar3;
  longlong lVar4;
  undefined8 uVar5;
  
                    /* 0x213f50  281  del_extra_cmt */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar5 = FUN_10006ac40();
  cVar3 = func_0x000100364590(uVar5,(longlong)param_2,0x53);
  if (cVar3 == '\0') {
    return 0;
  }
  uVar5 = 2000;
  if (param_2 != 1000) {
    if (param_2 != 2000) goto code_r0x000100212d43;
    uVar5 = 1000;
  }
  uVar2 = FUN_10006ac40(puVar1,param_1);
  lVar4 = netnode_qsupstr(uVar2,0,uVar5,0x53);
  if (lVar4 < 1) {
    FUN_100067210(*puVar1,param_1,0x2000);
  }
code_r0x000100212d43:
  FUN_10006c370(0x3a,param_1,param_2,0);
  return 1;
}

