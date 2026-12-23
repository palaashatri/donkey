// requested: invalidate_visea_cache
// resolved: invalidate_visea_cache @ 10007cd60


void invalidate_visea_cache(void)

{
  longlong lVar1;
  
                    /* 0x7cd60  972  invalidate_visea_cache */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  *(undefined8 *)(lVar1 + 0x510) = 0;
  *(undefined8 *)(lVar1 + 0x518) = 0xffffffffffffffff;
  *(undefined8 *)(lVar1 + 0x528) = 0xffffffffffffffff;
  *(undefined8 *)(lVar1 + 0x520) = 0xffffffffffffffff;
  return;
}

