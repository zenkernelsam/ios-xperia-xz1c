// -[DLWUdpTunnel asyncMatchRuleWithMeta:block:] @ 0x1001ba600 size=0x1cc
void __cdecl -[DLWUdpTunnel asyncMatchRuleWithMeta:block:](DLWUdpTunnel *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void (__fastcall **v7)(id, void *); // x20
  DLWRuleManager *v8; // x23
  void *v9; // x24
  void *v10; // x25
  id v11; // x22
  void *v12; // x23
  void *v13; // x24
  void *v14; // x23
  void *v15; // x0
  void *v16; // x24
  double v17; // d0

  v6 = objc_retain(a3);
  v7 = (void (__fastcall **)(id, void *))objc_retain(a4);
  objc_msgSend(v6, "setStart:", CFAbsoluteTimeGetCurrent());
  v8 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "domain"));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "destIP"));
  v11 = objc_retainAutoreleasedReturnValue(
          -[DLWRuleManager routingRuleOfDomain:ip:port:](
            v8,
            "routingRuleOfDomain:ip:port:",
            v9,
            v10,
            objc_msgSend(v6, "port")));
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "domain"));
  if ( v12 )
  {
    objc_msgSend(v11, "maybeVpnWithHost:", v12);
  }
  else
  {
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
    objc_msgSend(v11, "maybeVpnWithHost:", v13);
    objc_release(v13);
  }
  objc_release(v12);
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "ruleManager"));
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "logicalRules"));
  v16 = v15;
  if ( v15 && objc_msgSend(v15, "count") )
  {
    -[DLWUdpTunnel matchWithRules:meta:result:block:](self, "matchWithRules:meta:result:block:", v16, v6, v11, v7);
  }
  else
  {
    objc_msgSend(v6, "matchTime");
    objc_msgSend(v11, "setElapsed:", (unsigned int)v17);
    v7[2](v7, v11);
  }
  objc_release(v16);
  objc_release(v14);
  objc_release(v11);
  objc_release(v7);
  objc_release(v6);
}