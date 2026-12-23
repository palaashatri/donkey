// requested: new_tlm_dumper
// resolved: new_tlm_dumper @ 100399a10


void new_tlm_dumper(void)

{
  undefined8 *puVar1;
  
                    /* 0x399a10  1228  new_tlm_dumper */
  puVar1 = (undefined8 *)FUN_1015ef998(8);
  if (puVar1 == (undefined8 *)0x0) {
    return;
  }
  *puVar1 = &UNK_1019c41d8;
  return;
}

