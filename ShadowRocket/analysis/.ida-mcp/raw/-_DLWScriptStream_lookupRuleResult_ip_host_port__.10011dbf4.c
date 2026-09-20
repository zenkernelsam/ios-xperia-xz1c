// -[DLWScriptStream lookupRuleResult:ip:host:port:] @ 0x10011dbf4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWScriptStream lookupRuleResult:ip:host:port:](
        DLWScriptStream *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        unsigned __int16 a6)
{
  __int64 v6; // x23
  DLWRuleResult *v10; // x19
  id v11; // x21
  id v12; // x22
  DLWRuleResult *v13; // x0
  DLWRuleResult *v14; // x24
  DLWRuleResult *v15; // x25
  unsigned int v16; // w26
  DLWRuleResult *v17; // x24
  unsigned int v18; // w25
  unsigned int v19; // w26
  DLWRuleResult *v20; // x24
  id v21; // x2
  DLWNetworkUsage *v22; // x23

  v6 = a6;
  v10 = (DLWRuleResult *)objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a5);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
  if ( !v13 )
    goto LABEL_6;
  v14 = v13;
  v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
  v16 = -[DLWRuleResult isPaused](v15, "isPaused");
  objc_release(v15);
  objc_release(v14);
  if ( !v16 )
    goto LABEL_6;
  if ( -[DLWRuleResult isFinal](v10, "isFinal")
    || (v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult")),
        v18 = -[DLWRuleResult order](v17, "order"),
        v19 = -[DLWRuleResult order](v10, "order"),
        objc_release(v17),
        v18 < v19) )
  {
    v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
    objc_release(v10);
    v10 = v20;
  }
  else
  {
LABEL_6:
    -[DLWScriptStream setLastResult:](self, "setLastResult:", v10);
  }
  if ( -[DLWRuleResult isVpn](v10, "isVpn") )
  {
    -[DLWScriptStream connectToProxyHost:onPort:result:](self, "connectToProxyHost:onPort:result:", v12, v6, v10);
  }
  else if ( -[DLWRuleResult isReject](v10, "isReject") )
  {
    -[DLWScriptStream rejectWithResult:](self, "rejectWithResult:", v10);
  }
  else
  {
    if ( objc_msgSend(v11, "length") )
      v21 = v11;
    else
      v21 = v12;
    -[DLWScriptStream lookupHost:port:](self, "lookupHost:port:", v21, v6);
    v22 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage direct](v22, "direct");
    objc_release(v22);
  }
  -[DLWScriptStream logRecordWithResult:](self, "logRecordWithResult:", v10);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
}
