// requested: get_qerrno
// resolved: get_qerrno @ 1003b3dc0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 get_qerrno(void)

{
  longlong unaff_GS_OFFSET;
  
                    /* 0x3b3dc0  756  get_qerrno */
  return *(undefined4 *)
          (*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108
          );
}

