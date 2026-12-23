// requested: set_path
// resolved: set_path @ 10020bbe0


void set_path(int param_1,char *param_2)

{
  ulonglong uVar1;
  code *pcVar2;
  longlong lVar3;
  longlong lVar4;
  longlong *plVar5;
  undefined8 unaff_RDI;
  
                    /* 0x20bbe0  1668  set_path */
  if (param_1 == 0) {
    plVar5 = plRam0000000101fddb40;
  }
  else if (param_1 == 1) {
    plVar5 = plRam0000000101fddb40 + 3;
  }
  else {
    if (param_1 != 2) {
      if (under_debugger == '\0') {
        interr(0x5bd);
        pcVar2 = (code *)swi(3);
        (*pcVar2)();
        return;
      }
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
    plVar5 = plRam0000000101fddb40 + 6;
  }
  if ((param_2 == (char *)0x0) || (*param_2 == '\0')) {
    if (*plVar5 != 0) {
      plVar5[1] = 0;
      qfree();
      *plVar5 = 0;
      plVar5[2] = 0;
    }
    return;
  }
  lVar4 = func_0x0001015f0e20(param_2);
  if (lVar4 == 0) {
    plVar5[1] = 0;
    return;
  }
  uVar1 = lVar4 + 1;
  if ((ulonglong)plVar5[2] < uVar1) {
    lVar3 = qvector_reserve(plVar5,*plVar5,uVar1,1,unaff_RDI);
    *plVar5 = lVar3;
  }
  plVar5[1] = uVar1;
  func_0x0001015f0dc6(*plVar5,param_2,lVar4);
  *(undefined1 *)(lVar4 + *plVar5) = 0;
  return;
}

