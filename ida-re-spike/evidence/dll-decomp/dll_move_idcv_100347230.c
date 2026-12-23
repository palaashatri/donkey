// requested: move_idcv
// resolved: move_idcv @ 100347230


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong move_idcv(char *param_1,char *param_2)

{
  char cVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  code *pcVar5;
  ulonglong uVar6;
  longlong unaff_GS_OFFSET;
  
                    /* 0x347230  1130  move_idcv */
  if (param_1 != param_2) {
    if ((*param_1 == '\n') && (param_1 = (char *)deref_idcv(param_1,1), param_1 == (char *)0x0)) {
      return (ulonglong)
             *(uint *)(*(longlong *)
                        (*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108
                      );
    }
    free_idcv(param_1);
    cVar1 = *param_2;
    *param_1 = cVar1;
    switch(cVar1) {
    case '\x02':
    case '\x05':
    case '\b':
    case '\t':
      *(undefined8 *)(param_1 + 8) = *(undefined8 *)(param_2 + 8);
      break;
    case '\x03':
    case '\n':
      uVar2 = *(undefined8 *)(param_2 + 0x10);
      *(undefined8 *)(param_1 + 8) = *(undefined8 *)(param_2 + 8);
      *(undefined8 *)(param_1 + 0x10) = uVar2;
      break;
    default:
      if (under_debugger == '\0') {
        interr(0x11a);
        pcVar5 = (code *)swi(3);
        uVar6 = (*pcVar5)();
        return uVar6;
      }
      pcVar5 = (code *)swi(3);
      uVar6 = (*pcVar5)();
      return uVar6;
    case '\x06':
      *(undefined4 *)(param_1 + 8) = *(undefined4 *)(param_2 + 8);
      break;
    case '\a':
      uVar2 = *(undefined8 *)(param_1 + 8);
      uVar3 = *(undefined8 *)(param_1 + 0x10);
      uVar4 = *(undefined8 *)(param_1 + 0x18);
      *(undefined8 *)(param_1 + 8) = *(undefined8 *)(param_2 + 8);
      *(undefined8 *)(param_1 + 0x10) = *(undefined8 *)(param_2 + 0x10);
      *(undefined8 *)(param_1 + 0x18) = *(undefined8 *)(param_2 + 0x18);
      *(undefined8 *)(param_2 + 8) = uVar2;
      *(undefined8 *)(param_2 + 0x10) = uVar3;
      *(undefined8 *)(param_2 + 0x18) = uVar4;
    }
    *param_2 = '\x02';
    param_2[8] = '\0';
    param_2[9] = '\0';
    param_2[10] = '\0';
    param_2[0xb] = '\0';
    param_2[0xc] = '\0';
    param_2[0xd] = '\0';
    param_2[0xe] = '\0';
    param_2[0xf] = '\0';
  }
  return 0;
}

