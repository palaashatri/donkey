// requested: inform_idc_about_debthread
// resolved: inform_idc_about_debthread @ 10004c250


void inform_idc_about_debthread(undefined8 param_1)

{
                    /* 0x4c250  947  inform_idc_about_debthread */
  *(undefined8 *)(*(longlong *)(lRam0000000101fddb40 + 0x628) + 0x10) = param_1;
  return;
}

