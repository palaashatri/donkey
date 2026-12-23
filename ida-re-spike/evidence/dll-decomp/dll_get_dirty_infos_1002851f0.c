// requested: get_dirty_infos
// resolved: get_dirty_infos @ 1002851f0


undefined8 get_dirty_infos(void)

{
  char cVar1;
  
                    /* 0x2851f0  573  get_dirty_infos */
  cVar1 = func_0x00010009ef90();
  if (cVar1 == '\0') {
    return 0;
  }
  return *(undefined8 *)(*(longlong *)(lRam0000000101fddb40 + 0x688) + 0x20);
}

