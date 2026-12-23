// requested: retrieve_custom_argloc
// resolved: retrieve_custom_argloc @ 1002610f0


undefined8 retrieve_custom_argloc(int param_1)

{
                    /* 0x2610f0  1574  retrieve_custom_argloc */
  if ((ulonglong)(param_1 - 7) < *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8e0)
     ) {
    return *(undefined8 *)
            (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x8d8) + -0x38 +
            (longlong)param_1 * 8);
  }
  return 0;
}

