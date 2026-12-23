// requested: is_database_flag
// resolved: is_database_flag @ 10020b7e0


undefined8 is_database_flag(uint param_1)

{
                    /* 0x20b7e0  989  is_database_flag */
  return CONCAT71((int7)((ulonglong)lRam0000000101fddb40 >> 8),
                  (*(uint *)(lRam0000000101fddb40 + 0x48) & param_1) != 0);
}

