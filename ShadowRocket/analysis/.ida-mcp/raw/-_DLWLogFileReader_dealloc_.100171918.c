// -[DLWLogFileReader dealloc] @ 0x100171918
void __cdecl -[DLWLogFileReader dealloc](DLWLogFileReader *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWLogFileReader closeFile](self, "closeFile");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWLogFileReader;
  -[DLWLogFileReader dealloc](&v3, "dealloc");
}
