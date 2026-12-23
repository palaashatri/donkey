// requested: bookmarks_t_erase
// resolved: bookmarks_t_erase @ 100103420


bool bookmarks_t_erase(undefined8 param_1,undefined4 param_2,undefined8 param_3)

{
  int iVar1;
  
                    /* 0x103420  100  bookmarks_t_erase */
  iVar1 = FUN_1000fae70(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2,&UNK_1019977f8
                        ,&UNK_10198f3cf,param_3);
  return iVar1 != -1;
}

