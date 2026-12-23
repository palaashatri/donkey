// requested: has_backup_metadata
// resolved: has_backup_metadata @ 100380740


undefined1 has_backup_metadata(void)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined8 *puVar3;
  
                    /* 0x380740  864  has_backup_metadata */
  puVar3 = (undefined8 *)get_func();
  if (puVar3 != (undefined8 *)0x0) {
    uVar1 = ea2node(*puVar3);
    lVar2 = netnode_blobsize(uVar1,0x109000,0x53);
    if (lVar2 != 0) {
      return 1;
    }
  }
  return 0;
}

