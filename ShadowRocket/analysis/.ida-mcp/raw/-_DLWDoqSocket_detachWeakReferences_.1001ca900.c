// -[DLWDoqSocket detachWeakReferences] @ 0x1001ca900 size=0x64
void __cdecl -[DLWDoqSocket detachWeakReferences](DLWDoqSocket *self, SEL a2)
{
  DLWRelaySocket *v3; // x19
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWDoqSocket;
  -[DLWDNSBaseSocket detachWeakReferences](&v4, "detachWeakReferences");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket relay](self, "relay"));
  -[DLWRelaySocket setDelegate:](v3, "setDelegate:", 0);
  objc_release(v3);
}