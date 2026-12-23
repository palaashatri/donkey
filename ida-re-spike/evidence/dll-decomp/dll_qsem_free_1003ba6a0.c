// requested: qsem_free
// resolved: qsem_free @ 1003ba6a0


bool qsem_free(void)

{
  int iVar1;
  
                    /* 0x3ba6a0  1419  qsem_free */
  iVar1 = CloseHandle();
  return iVar1 != 0;
}

