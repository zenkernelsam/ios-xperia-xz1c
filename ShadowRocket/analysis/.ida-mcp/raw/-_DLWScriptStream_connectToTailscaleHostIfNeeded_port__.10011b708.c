// -[DLWScriptStream connectToTailscaleHostIfNeeded:port:] @ 0x10011b708
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWScriptStream connectToTailscaleHostIfNeeded:port:](
        DLWScriptStream *self,
        SEL a2,
        id a3,
        unsigned __int16 a4)
{
  __int64 v4; // x20
  id v6; // x19
  DLWTailscaleTunnel *v7; // x23
  id v8; // x22

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel routingServerForHost:](v7, "routingServerForHost:", v6));
  objc_release(v7);
  if ( v8 )
    -[DLWScriptStream connectToTailscaleHost:port:server:exitNode:](
      self,
      "connectToTailscaleHost:port:server:exitNode:",
      v6,
      v4,
      v8,
      0);
  objc_release(v8);
  objc_release(v6);
  return v8 != 0;
}
