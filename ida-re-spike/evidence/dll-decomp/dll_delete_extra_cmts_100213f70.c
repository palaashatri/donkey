// requested: delete_extra_cmts
// resolved: delete_extra_cmts @ 100213f70


void delete_extra_cmts(undefined8 param_1,int param_2)

{
  undefined8 uVar1;
  undefined8 uVar2;
  longlong lVar3;
  uint uVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  
                    /* 0x213f70  315  delete_extra_cmts */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar5 = (ulonglong)param_2;
  uVar2 = FUN_10006ac40();
  lVar3 = netnode_qsupstr(uVar2,0,uVar5,0x53);
  while (-1 < lVar3) {
    uVar6 = uVar5 & 0xffffffff;
    uVar4 = (int)uVar5 + 1;
    uVar5 = (ulonglong)uVar4;
    FUN_100212cb0(uVar1,param_1,uVar6);
    uVar2 = FUN_10006ac40(uVar1,param_1);
    lVar3 = netnode_qsupstr(uVar2,0,(longlong)(int)uVar4,0x53);
  }
  return;
}

