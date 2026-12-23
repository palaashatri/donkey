{
  "function": {
    "name": "FUN_100206d30",
    "address": "100206d30"
  },
  "code": "\r\nvoid FUN_100206d30(longlong param_1)\r\n\r\n{\r\n  longlong lVar1;\r\n  undefined8 uVar2;\r\n  \r\n  lVar1 = *(longlong *)(param_1 + 0x668);\r\n  netnode_check(lVar1 + 0x798,\"$ nmSerEA\",0,1);\r\n  netnode_check(lVar1 + 0x7a0,\"$ nmSerN\",0,1);\r\n  uVar2 = netnode_altval(*(undefined8 *)(lVar1 + 0x7a0),0xffffffffffffffff,0x41);\r\n  *(undefined8 *)(lVar1 + 0x7a8) = uVar2;\r\n  netnode_check(lVar1 + 0x7c8,\"$ fixups\",0,1);\r\n  FUN_100363aa0(lVar1 + 0x788,param_1,\"$ patches\",0);\r\n  FUN_100363aa0(lVar1 + 0x738,param_1,\"$ imports\",0);\r\n  return;\r\n}\r\n\r\n",
  "truncated": false
}