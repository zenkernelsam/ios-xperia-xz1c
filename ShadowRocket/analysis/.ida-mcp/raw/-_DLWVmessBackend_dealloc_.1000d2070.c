// -[DLWVmessBackend dealloc] @ 0x1000d2070 size=0xa0
void __cdecl -[DLWVmessBackend dealloc](DLWVmessBackend *self, SEL a2)
{
  wa_buf_s *buf; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  if ( (-[DLWBackend flags](self, "flags") & 0x400) == 0 )
  {
    if ( self->encryptor )
    {
      sub_1001D1998();
      self->encryptor = 0;
    }
    if ( self->decryptor )
    {
      sub_1001D1998();
      self->decryptor = 0;
    }
    buf = self->buf;
    if ( buf )
    {
      sub_1000C153C(buf);
      free(self->buf);
      self->buf = 0;
    }
    -[DLWVmessBackend vlessStreamFree](self, "vlessStreamFree");
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWVmessBackend;
  -[DLWVmessBackend dealloc](&v4, "dealloc");
}