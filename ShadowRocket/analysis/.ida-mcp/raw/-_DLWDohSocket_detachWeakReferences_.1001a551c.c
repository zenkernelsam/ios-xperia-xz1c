// -[DLWDohSocket detachWeakReferences] @ 0x1001a551c size=0x64
void __cdecl -[DLWDohSocket detachWeakReferences](DLWDohSocket *self, SEL a2)
{
  DLWDoqSocket *v3; // x19
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWDohSocket;
  -[DLWDobSocket detachWeakReferences](&v4, "detachWeakReferences");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
  -[DLWDNSBaseSocket setDelegate:](v3, "setDelegate:", 0);
  objc_release(v3);
}