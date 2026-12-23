// requested: set_interr_throws
// resolved: set_interr_throws @ 1003b4060


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined1 set_interr_throws(undefined1 param_1)

{
  undefined1 uVar1;
  longlong lVar2;
  longlong unaff_GS_OFFSET;
  
                    /* 0x3b4060  1649  set_interr_throws */
  lVar2 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8);
  uVar1 = *(undefined1 *)(lVar2 + 0x10c);
  *(undefined1 *)(lVar2 + 0x10c) = param_1;
  return uVar1;
}

