// requested: del_value
// resolved: del_value @ 10007bfa0


void del_value(longlong param_1)

{
  undefined8 *puVar1;
  code *pcVar2;
  char cVar3;
  longlong lVar4;
  uint *puVar5;
  longlong lStack_18;
  longlong lStack_10;
  
                    /* 0x7bfa0  311  del_value */
  if (param_1 != -1) {
    puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
    FUN_1000721a0(puVar1,param_1,0);
    puVar5 = (uint *)puVar1[0x65];
    if ((puVar5 != (uint *)0xfffffffffffffffe) && (puVar1[100] == param_1)) {
      if (puVar5 == (uint *)0xffffffffffffffff) {
        puVar5 = (uint *)(puVar1[0x61] + 0x30);
        if ((*puVar5 & 0x100) == 0) {
          puVar5 = (uint *)0x0;
        }
      }
      else {
        if (puVar5 == (uint *)0x0) {
          return;
        }
        if ((*puVar5 & 0x100) == 0) {
          return;
        }
        puVar5 = (uint *)FUN_100064c70(puVar1[99],param_1);
        if ((uint *)puVar1[0x65] != puVar5) {
          if (under_debugger == '\0') {
            interr(0x34);
            pcVar2 = (code *)swi(3);
            (*pcVar2)();
            return;
          }
          pcVar2 = (code *)swi(3);
          (*pcVar2)();
          return;
        }
      }
      if (puVar5 != (uint *)0x0) {
        *puVar5 = *puVar5 & 0xfffffe00;
        FUN_100071830(param_1);
        if (puVar1[0x65] == -1) {
          cVar3 = FUN_10006fae0(puVar1,param_1,*puVar5);
          if (cVar3 == '\0') {
            FUN_10006b4c0(puVar1);
          }
          if ((puVar1[0x76] == 0) ||
             (lVar4 = rangeset_t_find_range(puVar1 + 0x75,param_1), lVar4 == 0)) {
            *(undefined1 *)(puVar1 + 0x7a) = 1;
          }
          else {
            lStack_10 = param_1 + 1;
            lStack_18 = param_1;
            rangeset_t_sub(puVar1 + 0x75,&lStack_18);
            *(undefined1 *)(puVar1 + 0x7a) = 1;
          }
        }
        func_0x00010002c4a0(*puVar1,param_1,param_1 + 1);
      }
    }
  }
  return;
}

