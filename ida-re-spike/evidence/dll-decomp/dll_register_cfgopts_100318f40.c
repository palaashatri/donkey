// requested: register_cfgopts
// resolved: register_cfgopts @ 100318f40


undefined8 register_cfgopts(longlong param_1,longlong param_2,longlong param_3,longlong param_4)

{
  ulonglong uVar1;
  longlong *plVar2;
  longlong lVar3;
  longlong *plVar4;
  ulonglong uVar5;
  
                    /* 0x318f40  1541  register_cfgopts */
  plVar2 = (longlong *)FUN_1002a03d0();
  uVar5 = 0;
  uVar1 = plVar2[1];
  if (uVar1 != 0) {
    plVar4 = (longlong *)*plVar2;
    do {
      if (param_1 == *plVar4) break;
      uVar5 = uVar5 + 1;
      plVar4 = plVar4 + 4;
    } while (uVar5 < uVar1);
  }
  if (param_2 == 0) {
    if (uVar5 == uVar1) {
      return 0;
    }
    lVar3 = uVar5 * 0x20 + *plVar2;
    func_0x0001015f0dc6(lVar3,lVar3 + 0x20,
                        (((longlong)((uVar1 * 0x20 - lVar3) + *plVar2) >> 5) + -1) * 0x20);
    plVar2[1] = plVar2[1] + -1;
  }
  else {
    if (uVar5 != uVar1) {
      return 0;
    }
    if ((ulonglong)plVar2[2] < uVar1 + 1) {
      lVar3 = qvector_reserve(plVar2,*plVar2,uVar1 + 1,0x20);
      *plVar2 = lVar3;
    }
    plVar4 = (longlong *)(plVar2[1] * 0x20 + *plVar2);
    *plVar4 = 0;
    plVar4[1] = 0;
    plVar4[2] = 0;
    plVar4[3] = 0;
    plVar2[1] = plVar2[1] + 1;
    *plVar4 = param_1;
    plVar4[1] = param_2;
    plVar4[2] = param_3;
    plVar4[3] = param_4;
  }
  return 1;
}

