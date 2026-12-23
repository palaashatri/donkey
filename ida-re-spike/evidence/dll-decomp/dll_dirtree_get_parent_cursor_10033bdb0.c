// requested: dirtree_get_parent_cursor
// resolved: dirtree_get_parent_cursor @ 10033bdb0


void dirtree_get_parent_cursor(longlong *param_1,longlong param_2,ulonglong *param_3)

{
  ulonglong uVar1;
  code *pcVar2;
  ulonglong *puVar3;
  longlong lVar4;
  ulonglong *puVar5;
  longlong lStack_18;
  longlong lStack_10;
  
                    /* 0x33bdb0  352  dirtree_get_parent_cursor */
  uVar1 = *param_3;
  lStack_18 = -1;
  lStack_10 = -1;
  if (uVar1 != 0xffffffffffffffff) {
    if (uVar1 == 0) {
      lStack_10 = 0;
    }
    else if (uVar1 < *(ulonglong *)(param_2 + 0x38)) {
      lVar4 = *(longlong *)(param_2 + 0x30);
      if ((*(byte *)(uVar1 * 0xc0 + 0xb8 + lVar4) & 2) == 0) {
        lStack_18 = *(longlong *)(uVar1 * 0xc0 + 0xb0 + lVar4);
        lStack_10 = 0;
        lVar4 = lVar4 + lStack_18 * 0xc0;
        puVar3 = *(ulonglong **)(lVar4 + 0x18);
        puVar5 = (ulonglong *)((longlong)puVar3 + *(longlong *)(lVar4 + 0x20) * 9);
        do {
          if (puVar3 == puVar5) {
code_r0x00010033be5a:
            if (under_debugger == '\0') {
              interr(0x6fe);
              pcVar2 = (code *)swi(3);
              (*pcVar2)();
              return;
            }
            pcVar2 = (code *)swi(3);
            (*pcVar2)();
            return;
          }
          if (((char)puVar3[1] != '\0') && (*puVar3 == uVar1)) {
            if (lStack_10 != -1) break;
            goto code_r0x00010033be5a;
          }
          lStack_10 = lStack_10 + 1;
          puVar3 = (ulonglong *)((longlong)puVar3 + 9);
        } while( true );
      }
    }
  }
  *param_1 = lStack_18;
  param_1[1] = lStack_10;
  return;
}

