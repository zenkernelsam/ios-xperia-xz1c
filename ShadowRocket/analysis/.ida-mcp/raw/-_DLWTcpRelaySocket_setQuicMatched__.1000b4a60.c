// -[DLWTcpRelaySocket setQuicMatched:] @ 0x1000b4a60
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpRelaySocket setQuicMatched:](DLWTcpRelaySocket *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x19
  DLWBackend *v5; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v3 = a3;
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWTcpRelaySocket;
  -[DLWRelaySocket setQuicMatched:](&v6, "setQuicMatched:");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  -[DLWBackend setQuicMatched:](v5, "setQuicMatched:", v3);
  objc_release(v5);
}
