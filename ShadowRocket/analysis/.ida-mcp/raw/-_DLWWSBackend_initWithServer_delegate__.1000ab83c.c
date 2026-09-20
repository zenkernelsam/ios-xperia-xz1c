// -[DLWWSBackend initWithServer:delegate:] @ 0x1000ab83c size=0x50
DLWWSBackend *__cdecl -[DLWWSBackend initWithServer:delegate:](DLWWSBackend *self, SEL a2, id a3, id a4)
{
  DLWWSBackend *v4; // x0
  DLWWSBackend *v5; // x19
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWWSBackend;
  v4 = -[DLWBackend initWithServer:delegate:](&v7, "initWithServer:delegate:", a3, a4);
  v5 = v4;
  if ( v4 )
    -[DLWWSBackend commonInit](v4, "commonInit");
  return v5;
}