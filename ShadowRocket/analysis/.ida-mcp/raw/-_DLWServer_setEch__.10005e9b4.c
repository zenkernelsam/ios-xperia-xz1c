// -[DLWServer setEch:] @ 0x10005e9b4
void __cdecl -[DLWServer setEch:](DLWServer *self, SEL a2, id a3)
{
  NSString *v4; // x0
  NSString *v5; // x19
  NSString *v6; // x0
  NSString *ech; // x8
  DLWServerECH *serverECH; // x0

  v4 = (NSString *)objc_retain(a3);
  v5 = v4;
  if ( self->_ech != v4 && !-[NSString isEqualToString:](v4, "isEqualToString:") )
  {
    v6 = (NSString *)-[NSString copy](v5, "copy");
    ech = self->_ech;
    self->_ech = v6;
    objc_release(ech);
    serverECH = self->_serverECH;
    self->_serverECH = 0;
    objc_release(serverECH);
  }
  objc_release(v5);
}
