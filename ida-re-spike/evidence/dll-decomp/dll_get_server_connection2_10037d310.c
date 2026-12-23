// requested: get_server_connection2
// resolved: get_server_connection2 @ 10037d310


undefined8 get_server_connection2(uint param_1)

{
  longlong lVar1;
  undefined8 *puVar2;
  uint uVar3;
  
                    /* 0x37d310  782  get_server_connection2 */
  uVar3 = param_1 & 0x7fffffff;
  if (uVar3 == 0) {
    puVar2 = (undefined8 *)0x101fe5b58;
    lVar1 = lRam0000000101fe5b58;
  }
  else if (uVar3 == 1) {
    puVar2 = (undefined8 *)0x101fe5b68;
    lVar1 = lRam0000000101fe5b68;
  }
  else if (uVar3 == 2) {
    puVar2 = (undefined8 *)0x101fe5b70;
    lVar1 = lRam0000000101fe5b70;
  }
  else {
    if (uVar3 != 3) {
      return 0;
    }
    puVar2 = (undefined8 *)0x101fe5b60;
    lVar1 = lRam0000000101fe5b60;
  }
  if ((lVar1 == 0) && (-1 < (int)param_1)) {
    FUN_10037a4a0(puVar2,uVar3,0);
  }
  return *puVar2;
}

