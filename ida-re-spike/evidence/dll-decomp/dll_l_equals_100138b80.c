// requested: l_equals
// resolved: l_equals @ 100138b80


bool l_equals(longlong *param_1,longlong *param_2)

{
  char cVar1;
  
                    /* 0x138b80  1046  l_equals */
  if (param_1 == param_2) {
    return true;
  }
  if ((param_1 != (longlong *)0x0) && (param_2 != (longlong *)0x0)) {
    cVar1 = (**(code **)(*param_1 + 0xa8))();
    if (cVar1 != '\0') {
      return (int)param_1[1] == (int)param_2[1];
    }
  }
  return false;
}

