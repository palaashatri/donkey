// requested: get_error_data
// resolved: get_error_data @ 1003b3d20


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 get_error_data(uint param_1)

{
  code *pcVar1;
  undefined8 uVar2;
  longlong unaff_GS_OFFSET;
  
                    /* 0x3b3d20  597  get_error_data */
  if (param_1 < 4) {
    return *(undefined8 *)
            (*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) +
             (longlong)(int)param_1 * 8 + 0x10);
  }
  if (under_debugger == '\0') {
    interr(0x1e2);
    pcVar1 = (code *)swi(3);
    uVar2 = (*pcVar1)();
    return uVar2;
  }
  pcVar1 = (code *)swi(3);
  uVar2 = (*pcVar1)();
  return uVar2;
}

