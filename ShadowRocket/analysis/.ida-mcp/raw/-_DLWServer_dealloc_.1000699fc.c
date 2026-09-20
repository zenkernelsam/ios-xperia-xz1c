// -[DLWServer dealloc] @ 0x1000699fc
void __cdecl -[DLWServer dealloc](DLWServer *self, SEL a2)
{
  $8FDA115C7D1F9B719A00C499D3F4E9D5 *port_range_ctx; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  if ( -[DLWServer supportsL3](self, "supportsL3") )
    -[DLWServer setValue:forKey:](self, "setValue:forKey:", 0, CFSTR("lowSocket"));
  if ( self->_settings )
  {
    sub_1000EB348();
    self->_settings = 0;
  }
  port_range_ctx = self->_port_range_ctx;
  if ( port_range_ctx )
  {
    free(port_range_ctx);
    self->_port_range_ctx = 0;
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWServer;
  -[DLWServer dealloc](&v4, "dealloc");
}
