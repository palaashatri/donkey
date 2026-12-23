{
  "function": {
    "name": "FUN_1015f5480",
    "address": "1015f5480"
  },
  "code": "\r\nundefined8 FUN_1015f5480(void)\r\n\r\n{\r\n  undefined8 uVar1;\r\n  longlong local_res18 [2];\r\n  \r\n  uVar1 = *(undefined8 *)(DAT_101fddb40 + 0x668);\r\n  netnode_check(local_res18,\"$ hidden_ranges\",0,0);\r\n  if (local_res18[0] != -1) {\r\n    FUN_1000701c0(uVar1);\r\n    FUN_100076ba0(uVar1);\r\n  }\r\n  return 1;\r\n}\r\n\r\n",
  "truncated": false
}