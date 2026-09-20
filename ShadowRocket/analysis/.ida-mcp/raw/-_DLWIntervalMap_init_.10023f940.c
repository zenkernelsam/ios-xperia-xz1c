// -[DLWIntervalMap init] @ 0x10023f940
DLWIntervalMap *__cdecl -[DLWIntervalMap init](DLWIntervalMap *self, SEL a2)
{
  DLWIntervalMap *v2; // x19
  _QWORD *v3; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWIntervalMap;
  v2 = -[DLWIntervalMap init](&v5, "init");
  if ( v2 )
  {
    v3 = operator new(0x20u);
    v3[1] = 0;
    *v3 = v3 + 1;
    v3[2] = 0;
    v3[3] = 0;
    v2->_imap = v3;
  }
  return v2;
}
