// -[DLWDobSocket detachWeakReferences] @ 0x1000a8844 size=0x88
void __cdecl -[DLWDobSocket detachWeakReferences](DLWDobSocket *self, SEL a2)
{
  DLWBackend *v3; // x20
  DLWChainSocket *v4; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWDobSocket;
  -[DLWDNSBaseSocket detachWeakReferences](&v5, "detachWeakReferences");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  -[DLWBackend setDelegate:](v3, "setDelegate:", 0);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  -[DLWChainSocket setDelegate:](v4, "setDelegate:", 0);
  objc_release(v4);
}