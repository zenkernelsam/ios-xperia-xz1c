// -[DLWTunnelControlDispatcher handleGroupRequest:packet:] @ 0x1001de068 size=0xa8
void __cdecl -[DLWTunnelControlDispatcher handleGroupRequest:packet:](
        DLWTunnelControlDispatcher *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x22
  id v7; // x19
  DLWRuleManager *v8; // x21
  id v9; // x23

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager allPolicyGroupResults](v8, "allPolicyGroupResults"));
  objc_release(v8);
  -[DLWTunnelControlDispatcher writeResponsePayload:error:request:packet:](
    self,
    "writeResponsePayload:error:request:packet:",
    v9,
    0,
    v7,
    v6);
  objc_release(v6);
  objc_release(v7);
  objc_release(v9);
}