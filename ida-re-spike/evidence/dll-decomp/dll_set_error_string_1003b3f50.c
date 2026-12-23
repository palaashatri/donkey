// requested: set_error_string
// resolved: set_error_string @ 1003b3f50


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_error_string(uint param_1,char *param_2)

{
  longlong *plVar1;
  longlong lVar2;
  code *pcVar3;
  longlong lVar4;
  undefined1 *puVar5;
  longlong lVar6;
  longlong unaff_GS_OFFSET;
  
                    /* 0x3b3f50  1625  set_error_string */
  if (param_1 < 4) {
    lVar6 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x10
    ;
    lVar2 = lVar6 + (longlong)(int)param_1 * 0x18;
    plVar1 = (longlong *)(lVar2 + 0x20);
    if (param_2 == (char *)0x0) {
      if (*plVar1 != 0) {
        *(undefined8 *)(lVar2 + 0x28) = 0;
        qfree();
        *plVar1 = 0;
        *(undefined8 *)(lVar2 + 0x30) = 0;
      }
    }
    else if (*param_2 == '\0') {
      if (*(ulonglong *)(lVar2 + 0x30) < 2) {
        lVar4 = qvector_reserve(plVar1,*plVar1,2,1);
        *plVar1 = lVar4;
      }
      *(undefined8 *)(lVar2 + 0x28) = 2;
      *(char *)*plVar1 = (char)_UNK_10198fc08;
      *(undefined1 *)(*plVar1 + 1) = 0;
      puVar5 = (undefined1 *)0x101fdda60;
      if (*(longlong *)(lVar2 + 0x28) != 0) {
        puVar5 = (undefined1 *)*plVar1;
      }
      *puVar5 = 0;
    }
    else {
      FUN_10002a8e0(plVar1);
    }
    *(longlong *)(lVar6 + (longlong)(int)param_1 * 8) = *plVar1;
    return;
  }
  if (under_debugger == '\0') {
    interr(0x1e1);
    pcVar3 = (code *)swi(3);
    (*pcVar3)();
    return;
  }
  pcVar3 = (code *)swi(3);
  (*pcVar3)();
  return;
}

