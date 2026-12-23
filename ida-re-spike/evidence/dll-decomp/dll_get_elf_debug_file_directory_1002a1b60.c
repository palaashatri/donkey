// requested: get_elf_debug_file_directory
// resolved: get_elf_debug_file_directory @ 1002a1b60


undefined * get_elf_debug_file_directory(void)

{
  char cVar1;
  undefined8 *puVar2;
  
                    /* 0x2a1b60  583  get_elf_debug_file_directory */
  cVar1 = netnode_inited();
  if (cVar1 == '\0') {
    puVar2 = (undefined8 *)0x101fde058;
  }
  else {
    puVar2 = (undefined8 *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x170);
  }
  if (puVar2[1] == 0) {
    return &UNK_10198c24b;
  }
  return (undefined *)*puVar2;
}

