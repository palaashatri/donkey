// requested: skip_spaces
// resolved: skip_spaces @ 1003c6090


char * skip_spaces(char *param_1)

{
  int iVar1;
  
                    /* 0x3c6090  1739  skip_spaces */
  if (param_1 != (char *)0x0) {
    for (; -1 < *param_1; param_1 = param_1 + 1) {
      iVar1 = isspace(*param_1);
      if (iVar1 == 0) {
        return param_1;
      }
    }
  }
  return param_1;
}

