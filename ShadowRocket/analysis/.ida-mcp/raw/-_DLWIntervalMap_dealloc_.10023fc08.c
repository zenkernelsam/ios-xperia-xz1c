// -[DLWIntervalMap dealloc] @ 0x10023fc08
void __cdecl -[DLWIntervalMap dealloc](DLWIntervalMap *self, SEL a2)
{
  _QWORD *imap; // x20
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  imap = self->_imap;
  if ( imap )
  {
    sub_10023FC68(self->_imap, imap[1]);
    operator delete(imap);
  }
  self->_imap = 0;
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWIntervalMap;
  -[DLWIntervalMap dealloc](&v4, "dealloc");
}
