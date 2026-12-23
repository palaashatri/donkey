// requested: print_auto_state
// resolved: print_auto_state @ 1000f1d90


undefined8 print_auto_state(undefined8 *param_1)

{
  longlong *plVar1;
  longlong lVar2;
  code *pcVar3;
  char cVar4;
  undefined1 uVar5;
  uint uVar6;
  undefined8 uVar7;
  undefined *puVar8;
  
                    /* 0xf1d90  1309  print_auto_state */
  cVar4 = func_0x00010009ef90();
  if (cVar4 != '\0') {
    plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
    lVar2 = *(longlong *)(*plVar1 + 0x5e0);
    cVar4 = FUN_1001da1c0(*plVar1,0x2c,4);
    if ((*(char *)(lVar2 + 0x6c) != cVar4) ||
       ((*(char *)(lVar2 + 0x6c) != '\0' &&
        (((*(longlong *)(lVar2 + 0x60) != *(longlong *)(lVar2 + 0x10) ||
          (*(int *)(lVar2 + 0x68) != *(int *)(lVar2 + 8))) ||
         ((*(longlong *)(lVar2 + 0x60) == -1 &&
          (cVar4 = FUN_1001da1c0(*plVar1,2,1), cVar4 != *(char *)(lVar2 + 0x6d))))))))) {
      uVar5 = FUN_1001da1c0(*plVar1,0x2c,4);
      *(undefined1 *)(lVar2 + 0x6c) = uVar5;
      *(undefined8 *)(lVar2 + 0x60) = *(undefined8 *)(lVar2 + 0x10);
      *(undefined4 *)(lVar2 + 0x68) = *(undefined4 *)(lVar2 + 8);
      *param_1 = *(undefined8 *)(lVar2 + 0x10);
      *(undefined1 *)((longlong)param_1 + 0xc) = 0;
      if (*(char *)(lVar2 + 0x6c) != '\0') {
        if ((*(longlong *)(lVar2 + 0x60) != -1) &&
           (cVar4 = FUN_1001da1c0(*plVar1,2,1), cVar4 != '\0')) {
          if (*(int *)(lVar2 + 0x68) == 0) {
            puVar8 = &UNK_101997458;
          }
          else {
            uVar6 = FUN_1000eebf0();
            if (0xd < uVar6) {
              if (under_debugger == '\0') {
                interr(0x2b);
                pcVar3 = (code *)swi(3);
                uVar7 = (*pcVar3)();
                return uVar7;
              }
              pcVar3 = (code *)swi(3);
              uVar7 = (*pcVar3)();
              return uVar7;
            }
            puVar8 = *(undefined **)(&UNK_1019973b0 + (ulonglong)uVar6 * 8);
          }
          qsnprintf((longlong)param_1 + 0xc,0x40,&UNK_101997460,puVar8,*(undefined4 *)(param_1 + 1),
                    *(undefined8 *)(lVar2 + 0x60));
          return 1;
        }
        cVar4 = FUN_1001da1c0(*plVar1,2,1);
        *(char *)(lVar2 + 0x6d) = cVar4;
        puVar8 = &UNK_101997478;
        if (cVar4 != '\0') {
          puVar8 = &UNK_101997468;
        }
        qstrncpy((longlong)param_1 + 0xc,puVar8,0x40);
      }
      return 1;
    }
  }
  return 0;
}

