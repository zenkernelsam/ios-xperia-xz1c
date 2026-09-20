// -[DLWUdpRelaySocket connectToHost:port:] @ 0x1000b4164
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWUdpRelaySocket connectToHost:port:](DLWUdpRelaySocket *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x21
  NSString *v6; // x20
  DLWServer *v7; // x22
  NSString *v8; // x22

  v4 = a4;
  v6 = (NSString *)objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket finalHost](self, "finalHost"));
    objc_release(v6);
    v4 = -[DLWUdpRelaySocket finalPort](self, "finalPort");
    v6 = v8;
  }
  -[DLWRelaySocket lookupHost:port:](self, "lookupHost:port:", v6, v4);
  objc_release(v6);
}
