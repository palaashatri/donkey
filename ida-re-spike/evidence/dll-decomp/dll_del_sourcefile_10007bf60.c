// requested: del_sourcefile
// resolved: del_sourcefile @ 10007bf60


undefined8 del_sourcefile(ulonglong param_1)

{
  longlong lVar1;
  longlong *plVar2;
  undefined8 uVar3;
  undefined8 *puVar4;
  
                    /* 0x7bf60  303  del_sourcefile */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  puVar4 = (undefined8 *)(lVar1 + 0x448);
  if ((((*(longlong *)(lVar1 + 0x468) == 0) ||
       (plVar2 = (longlong *)FUN_1001ca2c0(),
       plVar2 == (longlong *)
                 ((*(longlong **)(lVar1 + 0x468))[1] * 0x10 + **(longlong **)(lVar1 + 0x468)))) ||
      (param_1 < *(ulonglong *)*plVar2)) ||
     ((((ulonglong *)*plVar2)[1] <= param_1 || (0 < (int)plVar2[1])))) {
    uVar3 = 0;
  }
  else {
    FUN_10013be90(puVar4,&UNK_10199c978,param_1,1);
    FUN_100139b20(*(longlong *)(lVar1 + 0x468) + 0x40,1,puVar4,*plVar2);
    func_0x000100364590(*puVar4,*(undefined8 *)*plVar2,0x153);
    FUN_10013dda0(puVar4,*plVar2,&UNK_10198f3cf,0);
    FUN_10013dda0(puVar4,*plVar2,&UNK_10198f3cf,1);
    if (*(code **)(lVar1 + 0x490) != (code *)0x0) {
      (**(code **)(lVar1 + 0x490))(*plVar2);
    }
    FUN_100139df0(*(undefined8 *)(lVar1 + 0x468),plVar2);
    uVar3 = 1;
  }
  return uVar3;
}

