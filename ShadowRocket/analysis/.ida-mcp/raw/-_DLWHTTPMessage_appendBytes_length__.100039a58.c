// -[DLWHTTPMessage appendBytes:length:] @ 0x100039a58
bool __cdecl -[DLWHTTPMessage appendBytes:length:](DLWHTTPMessage *self, SEL a2, const void *a3, unsigned __int64 a4)
{
  int v7; // w19
  NSData *v8; // x0
  NSData *errData; // x8

  v7 = llhttp_execute(&self->_parser, a3, a4);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, a4));
    errData = self->_errData;
    self->_errData = v8;
    objc_release(errData);
  }
  else
  {
    self->_location += a4;
  }
  return v7 == 0;
}
