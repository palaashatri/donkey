{
  "function": {
    "name": "FUN_10025c7d0",
    "address": "10025c7d0"
  },
  "code": "\r\nundefined8 * FUN_10025c7d0(undefined8 *param_1)\r\n\r\n{\r\n  longlong lVar1;\r\n  undefined8 local_res10 [3];\r\n  \r\n  *param_1 = 0;\r\n  param_1[1] = 0;\r\n  param_1[2] = 0;\r\n  local_res10[0] = 0xffffffffffffffff;\r\n  netnode_check(local_res10,\"$ loader name\",0,1,1);\r\n  lVar1 = netnode_qsupstr(local_res10[0],param_1,1,0x53);\r\n  if (0 < lVar1) {\r\n    return param_1;\r\n  }\r\n                    /* WARNING: Subroutine does not return */\r\n  FUN_10004a6a0(\"Can\\'t determine the loader name\");\r\n}\r\n\r\n",
  "truncated": false
}