// requested: dirtree_resolve_cursor
// resolved: dirtree_resolve_cursor @ 10033c0b0


void dirtree_resolve_cursor(undefined8 *param_1,longlong param_2,ulonglong *param_3)

{
  ulonglong uVar1;
  longlong lVar2;
  undefined1 uVar3;
  longlong lVar4;
  undefined8 uVar5;
  
  uVar3 = uRam0000000101f6ccd8;
                    /* 0x33c0b0  364  dirtree_resolve_cursor */
  uVar1 = *param_3;
  if ((uVar1 == 0xffffffffffffffff) && (param_3[1] == 0)) {
    *param_1 = uRam0000000101f6ccd0;
    *(undefined1 *)(param_1 + 1) = uVar3;
    return;
  }
  uVar5 = uRam0000000101f6ccf0;
  uVar3 = uRam0000000101f6ccf8;
  if (uVar1 < *(ulonglong *)(param_2 + 0x38)) {
    lVar4 = *(longlong *)(param_2 + 0x30) + uVar1 * 0xc0;
    if (param_3[1] < *(ulonglong *)(lVar4 + 0x20)) {
      lVar2 = param_3[1] * 9;
      lVar4 = *(longlong *)(lVar4 + 0x18);
      uVar5 = *(undefined8 *)(lVar2 + lVar4);
      uVar3 = *(undefined1 *)(lVar2 + 8 + lVar4);
    }
  }
  *param_1 = uVar5;
  *(undefined1 *)(param_1 + 1) = uVar3;
  return;
}

