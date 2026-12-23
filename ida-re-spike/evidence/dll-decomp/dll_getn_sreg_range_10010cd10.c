// requested: getn_sreg_range
// resolved: getn_sreg_range @ 10010cd10


bool getn_sreg_range(undefined8 *param_1,int param_2,uint param_3)

{
  longlong lVar1;
  undefined8 uVar2;
  longlong *plVar3;
  undefined8 *puVar4;
  
                    /* 0x10cd10  856  getn_sreg_range */
  lVar1 = (*(longlong **)(lRam0000000101fddb40 + 0x668))[2];
  if ((param_2 < *(int *)(lVar1 + 0x44)) || (*(int *)(lVar1 + 0x48) < param_2)) {
    return false;
  }
  plVar3 = (longlong *)
           FUN_100107ac0(*(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c8));
  if ((ulonglong)param_3 < (ulonglong)plVar3[1]) {
    puVar4 = (undefined8 *)((ulonglong)param_3 * 0x21 + *plVar3);
    if ((puVar4 != (undefined8 *)0x0) && (param_1 != (undefined8 *)0x0)) {
      uVar2 = puVar4[1];
      *param_1 = *puVar4;
      param_1[1] = uVar2;
      uVar2 = puVar4[3];
      param_1[2] = puVar4[2];
      param_1[3] = uVar2;
      return puVar4 != (undefined8 *)0x0;
    }
  }
  else {
    puVar4 = (undefined8 *)0x0;
  }
  return puVar4 != (undefined8 *)0x0;
}

