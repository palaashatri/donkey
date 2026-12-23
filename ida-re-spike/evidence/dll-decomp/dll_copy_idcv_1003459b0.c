// requested: copy_idcv
// resolved: copy_idcv @ 1003459b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong copy_idcv(char *param_1,char *param_2)

{
  int *piVar1;
  char cVar2;
  longlong lVar3;
  code *pcVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  longlong unaff_GS_OFFSET;
  
                    /* 0x3459b0  205  copy_idcv */
  if (param_1 != param_2) {
    if ((*param_1 == '\n') && (param_1 = (char *)deref_idcv(param_1,1), param_1 == (char *)0x0)) {
      return (ulonglong)
             *(uint *)(*(longlong *)
                        (*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108
                      );
    }
    free_idcv(param_1);
    cVar2 = *param_2;
    *param_1 = cVar2;
    switch(cVar2) {
    case '\x02':
    case '\b':
    case '\t':
      *(undefined8 *)(param_1 + 8) = *(undefined8 *)(param_2 + 8);
      break;
    case '\x03':
    case '\n':
      uVar5 = *(undefined8 *)(param_2 + 0x10);
      *(undefined8 *)(param_1 + 8) = *(undefined8 *)(param_2 + 8);
      *(undefined8 *)(param_1 + 0x10) = uVar5;
      return 0;
    default:
      if (under_debugger == '\0') {
        interr(0x11b);
        pcVar4 = (code *)swi(3);
        uVar6 = (*pcVar4)();
        return uVar6;
      }
      pcVar4 = (code *)swi(3);
      uVar6 = (*pcVar4)();
      return uVar6;
    case '\x05':
      lVar3 = *(longlong *)(param_2 + 8);
      *(longlong *)(param_1 + 8) = lVar3;
      piVar1 = (int *)(lVar3 + 0x10);
      *piVar1 = *piVar1 + 1;
      return 0;
    case '\x06':
      *(undefined4 *)(param_1 + 8) = *(undefined4 *)(param_2 + 8);
      return 0;
    case '\a':
      FUN_10002dfd0(param_1 + 8,param_2 + 8);
      return 0;
    }
  }
  return 0;
}

