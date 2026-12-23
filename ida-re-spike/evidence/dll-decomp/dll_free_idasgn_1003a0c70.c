// requested: free_idasgn
// resolved: free_idasgn @ 1003a0c70


void free_idasgn(longlong param_1)

{
  longlong *plVar1;
  longlong lVar2;
  longlong lVar3;
  longlong lVar4;
  
                    /* 0x3a0c70  493  free_idasgn */
  if (param_1 != 0) {
    if (*(code **)(param_1 + 0x58) != (code *)0x0) {
      (**(code **)(param_1 + 0x58))();
    }
    lVar4 = *(longlong *)(param_1 + 0x50);
    if (lVar4 != 0) {
      FUN_10039f100(lVar4);
      func_0x0001015ef9d4(lVar4,0x10);
    }
    if (*(longlong *)(param_1 + 0x38) != 0) {
      *(undefined8 *)(param_1 + 0x40) = 0;
      func_0x0001003afc60();
      *(undefined8 *)(param_1 + 0x38) = 0;
      *(undefined8 *)(param_1 + 0x48) = 0;
    }
    plVar1 = *(longlong **)(param_1 + 0x30);
    if (plVar1 != (longlong *)0x0) {
      if (*plVar1 != 0) {
        lVar4 = plVar1[1];
        if (lVar4 != 0) {
          lVar3 = 0;
          do {
            lVar2 = *plVar1 + lVar3;
            if (*(longlong *)(lVar2 + 0x48) != 0) {
              *(undefined8 *)(lVar2 + 0x50) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar2 + 0x48) = 0;
              *(undefined8 *)(lVar2 + 0x58) = 0;
            }
            if (*(longlong *)(lVar2 + 0x20) != 0) {
              *(undefined8 *)(lVar2 + 0x28) = 0;
              func_0x0001003afc60();
              *(undefined8 *)(lVar2 + 0x20) = 0;
              *(undefined8 *)(lVar2 + 0x30) = 0;
            }
            FUN_1000c5330(lVar2 + 8);
            lVar3 = lVar3 + 0x68;
            lVar4 = lVar4 + -1;
          } while (lVar4 != 0);
        }
        plVar1[1] = 0;
        func_0x0001003afc60(*plVar1);
        *plVar1 = 0;
        plVar1[2] = 0;
      }
      func_0x0001003afc60(plVar1);
    }
    if (*(longlong *)(param_1 + 0x38) != 0) {
      *(undefined8 *)(param_1 + 0x40) = 0;
      func_0x0001003afc60();
      *(undefined8 *)(param_1 + 0x38) = 0;
      *(undefined8 *)(param_1 + 0x48) = 0;
    }
    func_0x0001015ef9d4(param_1,0x60);
  }
  return;
}

