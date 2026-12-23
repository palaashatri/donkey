// requested: set_error_data
// resolved: set_error_data @ 1003b3f00


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_error_data(uint param_1,undefined8 param_2)

{
  code *pcVar1;
  longlong unaff_GS_OFFSET;
  
                    /* 0x3b3f00  1624  set_error_data */
  if (param_1 < 4) {
    *(undefined8 *)
     (*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) +
      (longlong)(int)param_1 * 8 + 0x10) = param_2;
    return;
  }
  if (under_debugger == '\0') {
    interr(0x1e0);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

