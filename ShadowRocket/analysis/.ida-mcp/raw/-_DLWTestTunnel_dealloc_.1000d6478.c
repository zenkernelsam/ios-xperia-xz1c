// -[DLWTestTunnel dealloc] @ 0x1000d6478 size=0x5c
void __cdecl -[DLWTestTunnel dealloc](DLWTestTunnel *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
  -[NSMutableDictionary removeAllObjects](v3, "removeAllObjects");
  objc_release(v3);
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWTestTunnel;
  -[DLWTestTunnel dealloc](&v4, "dealloc");
}