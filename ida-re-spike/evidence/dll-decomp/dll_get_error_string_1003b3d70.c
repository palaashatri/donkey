// requested: get_error_string
// resolved: get_error_string @ 1003b3d70


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 get_error_string(uint param_1)

{
  code *pcVar1;
  undefined8 uVar2;
  longlong unaff_GS_OFFSET;
  
                    /* 0x3b3d70  598  get_error_string */
  if (param_1 < 4) {
    return *(undefined8 *)
            (*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) +
             (longlong)(int)param_1 * 0x18 + 0x30);
  }
  if (under_debugger == '\0') {
    interr(0x1e3);
    pcVar1 = (code *)swi(3);
    uVar2 = (*pcVar1)();
    return uVar2;
  }
  pcVar1 = (code *)swi(3);
  uVar2 = (*pcVar1)();
  return uVar2;
}

