// -[DLWHTTPMessage setBody:] @ 0x100039ea4
void __cdecl -[DLWHTTPMessage setBody:](DLWHTTPMessage *self, SEL a2, id a3)
{
  NSMutableData *body; // x0
  NSMutableData *v5; // x0
  NSMutableData *v6; // x8

  body = self->_body;
  if ( body )
  {
    -[NSMutableData setData:](body, "setData:", a3);
  }
  else
  {
    v5 = (NSMutableData *)objc_msgSend(a3, "mutableCopy");
    v6 = self->_body;
    self->_body = v5;
    objc_release(v6);
  }
}
