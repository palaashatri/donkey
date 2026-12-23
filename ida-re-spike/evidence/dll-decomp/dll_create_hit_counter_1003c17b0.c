// requested: create_hit_counter
// resolved: create_hit_counter @ 1003c17b0


/* WARNING: Removing unreachable block (ram,0x0001015ef9ce) */

void create_hit_counter(void)

{
  code *pcVar1;
  longlong lVar2;
  int iVar3;
  
                    /* 0x3c17b0  223  create_hit_counter */
  do {
    lVar2 = func_0x0001015f0e56(1);
    if (lVar2 != 0) {
      return;
    }
    iVar3 = func_0x0001015f0e74(1);
  } while (iVar3 != 0);
  FUN_1003afb20();
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

