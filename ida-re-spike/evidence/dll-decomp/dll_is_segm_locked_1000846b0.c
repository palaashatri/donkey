// requested: is_segm_locked
// resolved: is_segm_locked @ 1000846b0


bool is_segm_locked(undefined8 param_1)

{
  int iVar1;
  
                    /* 0x846b0  1025  is_segm_locked */
  iVar1 = FUN_10013adc0(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x538,param_1);
  return 0 < iVar1;
}

