// -[DLWDohSocket initWithDelegate:queue:] @ 0x1001a5580 size=0x50
DLWDohSocket *__cdecl -[DLWDohSocket initWithDelegate:queue:](DLWDohSocket *self, SEL a2, id a3, id a4)
{
  DLWDohSocket *v4; // x0
  DLWDohSocket *v5; // x19
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWDohSocket;
  v4 = -[DLWDNSBaseSocket initWithDelegate:queue:](&v7, "initWithDelegate:queue:", a3, a4);
  v5 = v4;
  if ( v4 )
    -[DLWDohSocket setup](v4, "setup");
  return v5;
}