// requested: cliopts_t_usage
// resolved: cliopts_t_usage @ 1003c05f0


void cliopts_t_usage(longlong param_1,undefined1 param_2)

{
  char cVar1;
  ulonglong uVar2;
  char *pcVar3;
  undefined8 uVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  code *pcVar7;
  undefined *puVar8;
  undefined1 auStack_38 [32];
  
                    /* 0x3c05f0  182  cliopts_t_usage */
  func_0x00010002a520(auStack_38);
  uVar2 = func_0x0001002cb040(param_1);
  uVar6 = 0;
  if (uVar2 != 0) {
    do {
      pcVar3 = (char *)func_0x0001001d0bd0(param_1,uVar6);
      if (*pcVar3 == '\0') {
        FUN_10002b3f0(auStack_38,&UNK_1019b51d0);
      }
      else {
        puVar8 = &UNK_1019c580c;
        if (*(int *)(pcVar3 + 0x20) != 0) {
          puVar8 = &UNK_10198fc5c;
        }
        FUN_10002b590(auStack_38,&UNK_1019c8688,(int)*pcVar3,puVar8);
      }
      if (*(longlong *)(pcVar3 + 8) != 0) {
        puVar8 = &UNK_10198f3cf;
        if (*(int *)(pcVar3 + 0x20) != 0) {
          puVar8 = &UNK_10198fc5c;
        }
        FUN_10002b590(auStack_38,&UNK_1019c8690,*(longlong *)(pcVar3 + 8),puVar8);
      }
      FUN_10002b3f0(auStack_38,&UNK_10198fc08);
      FUN_10002b3f0(auStack_38,*(undefined8 *)(pcVar3 + 0x10));
      FUN_10002b3f0(auStack_38,&UNK_101991958);
      uVar6 = uVar6 + 1;
    } while (uVar6 < uVar2);
  }
  pcVar7 = FUN_1003c1200;
  if (*(code **)(param_1 + 0x48) != (code *)0x0) {
    pcVar7 = *(code **)(param_1 + 0x48);
  }
  uVar4 = func_0x00010002b570(auStack_38);
  uVar5 = func_0x00010002b570(param_1 + 0x18);
  uVar5 = func_0x0001003b49f0(uVar5);
  (*pcVar7)(&UNK_1019c86a0,uVar5,uVar4);
  cVar1 = func_0x00010002ea00(param_1 + 0x30);
  if (cVar1 == '\0') {
    uVar4 = func_0x00010002b570(param_1 + 0x30);
    (*pcVar7)(&UNK_1019b0e84,uVar4);
  }
  qexit(param_2);
  pcVar7 = (code *)swi(3);
  (*pcVar7)();
  return;
}

