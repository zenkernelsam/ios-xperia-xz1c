// -[DLWScriptRocket stop] @ 0x1001b5030
void __cdecl -[DLWScriptRocket stop](DLWScriptRocket *self, SEL a2)
{
  DLWPacketTunnelProvider *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  -[DLWPacketTunnelProvider stopTunnelWithReason:completionHandler:](
    v2,
    "stopTunnelWithReason:completionHandler:",
    1,
    &stru_10071D8D8);
  objc_release(v2);
}
