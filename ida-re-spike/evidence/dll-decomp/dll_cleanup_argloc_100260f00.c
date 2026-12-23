// requested: cleanup_argloc
// resolved: cleanup_argloc @ 100260f00


void cleanup_argloc(int *param_1)

{
  int iVar1;
  longlong *plVar2;
  longlong lVar3;
  code *pcVar4;
  
                    /* 0x260f00  174  cleanup_argloc */
  iVar1 = *param_1;
  if (iVar1 == 2) {
    plVar2 = *(longlong **)(param_1 + 2);
    if (plVar2 != (longlong *)0x0) {
      if (*plVar2 != 0) {
        FUN_10023c680(plVar2,0);
        func_0x0001003afc60(*plVar2);
        *plVar2 = 0;
        plVar2[2] = 0;
      }
      func_0x0001003afc60(plVar2);
    }
  }
  else if (iVar1 == 5) {
    func_0x0001015ef9d4(*(undefined8 *)(param_1 + 2),0x10);
  }
  else if ((((6 < iVar1) &&
            ((ulonglong)(iVar1 - 7) <
             *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8e0))) &&
           (lVar3 = *(longlong *)
                     (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8d8) + -0x38 +
                     (longlong)iVar1 * 8), lVar3 != 0)) &&
          (pcVar4 = *(code **)(lVar3 + 0x18), pcVar4 != (code *)0x0)) {
    (*pcVar4)(param_1);
  }
  *param_1 = 0;
  param_1[2] = 0;
  param_1[3] = 0;
  return;
}

