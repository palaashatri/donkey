// requested: set_database_flag
// resolved: set_database_flag @ 10020bbc0


void set_database_flag(uint param_1,char param_2)

{
                    /* 0x20bbc0  1613  set_database_flag */
  if (param_2 == '\0') {
    *(uint *)(lRam0000000101fddb40 + 0x48) = ~param_1 & *(uint *)(lRam0000000101fddb40 + 0x48);
    return;
  }
  *(uint *)(lRam0000000101fddb40 + 0x48) = *(uint *)(lRam0000000101fddb40 + 0x48) | param_1;
  return;
}

