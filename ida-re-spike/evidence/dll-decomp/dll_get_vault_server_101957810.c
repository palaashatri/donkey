// requested: get_vault_server
// resolved: get_vault_server @ 101957810


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 * get_vault_server(void)

{
  undefined8 *puVar1;
  longlong unaff_GS_OFFSET;
  
                    /* 0x1957810  837  get_vault_server */
  if (*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) +
              0x138) < iRam0000000101ff58c0) {
    FUN_1015f06f0(0x101ff58c0);
    if (iRam0000000101ff58c0 == -1) {
      puVar1 = (undefined8 *)FUN_1015ef998(0xe8);
      if (puVar1 == (undefined8 *)0x0) {
        puVar1 = (undefined8 *)0x0;
      }
      else {
        *(undefined4 *)(puVar1 + 1) = 0x3c;
        *(undefined4 *)((longlong)puVar1 + 0xc) = 0x1c20;
        *(undefined4 *)(puVar1 + 2) = 10;
        *(undefined4 *)((longlong)puVar1 + 0x14) = 0x50;
        *(undefined4 *)(puVar1 + 3) = 8;
        *puVar1 = &UNK_101e2aa58;
        FUN_10029f140(puVar1 + 4);
      }
      puRam0000000101ff58b8 = puVar1;
      FUN_1015f0684(0x101ff58c0);
      return puRam0000000101ff58b8;
    }
  }
  return puRam0000000101ff58b8;
}

