// -[DLWMessageContext postTunnelMessage:] @ 0x1001550fc size=0x50
void __cdecl -[DLWMessageContext postTunnelMessage:](DLWMessageContext *self, SEL a2, id a3)
{
  id v4; // x20
  DLWMessageChannel *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMessageContext tunnelChannel](self, "tunnelChannel"));
  -[DLWMessageChannel postMessage:](v5, "postMessage:", v4);
  objc_release(v4);
  objc_release(v5);
}