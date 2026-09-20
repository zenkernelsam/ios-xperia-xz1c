// -[DLWGostBackend dealloc] @ 0x10007f844 size=0x60
void __cdecl -[DLWGostBackend dealloc](DLWGostBackend *self, SEL a2)
{
  wa_buf_s *buf; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  buf = self->buf;
  if ( buf )
  {
    sub_1000C153C(buf);
    free(self->buf);
    self->buf = 0;
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWGostBackend;
  -[DLWGostBackend dealloc](&v4, "dealloc");
}