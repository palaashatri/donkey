// requested: qgmtime
// resolved: qgmtime @ 1003af750


uint qgmtime(undefined8 param_1,longlong param_2)

{
  uint in_EAX;
  longlong alStackX_10 [3];
  
                    /* 0x3af750  1380  qgmtime */
  if (-1 < param_2) {
    alStackX_10[0] = param_2;
    in_EAX = _gmtime64_s(param_1,alStackX_10);
    if (in_EAX == 0) {
      return 1;
    }
  }
  return in_EAX & 0xffffff00;
}

