// -[DLWConfigReader dealloc] @ 0x100107a68
void __cdecl -[DLWConfigReader dealloc](DLWConfigReader *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWConfigReader setDb:](self, "setDb:", 0);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWConfigReader;
  -[DLWConfigReader dealloc](&v3, "dealloc");
}
