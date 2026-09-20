// -[DLWDNSCryptSession dealloc] @ 0x100079928 size=0x44
void __cdecl -[DLWDNSCryptSession dealloc](DLWDNSCryptSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWDNSCryptSession clear](self, "clear");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWDNSCryptSession;
  -[DLWDNSCryptSession dealloc](&v3, "dealloc");
}