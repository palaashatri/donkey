// requested: set_qerrno
// resolved: set_qerrno @ 1003b4090


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int set_qerrno(int param_1)

{
  longlong unaff_GS_OFFSET;
  
                    /* 0x3b4090  1671  set_qerrno */
  if (param_1 == -1) {
    return *(int *)(*(longlong *)
                     (*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108);
  }
  *(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108
          ) = param_1;
  return param_1;
}

