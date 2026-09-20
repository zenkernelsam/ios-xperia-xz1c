// -[DLWXHTTPConfig downloadAuthority] @ 0x10014745c
NSString *__cdecl -[DLWXHTTPConfig downloadAuthority](DLWXHTTPConfig *self, SEL a2)
{
  NSString *v3; // x0

  if ( -[NSString length](self->_downloadHTTPHost, "length") )
    v3 = objc_retain(self->_downloadHTTPHost);
  else
    v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig authority](self, "authority"));
  return objc_autoreleaseReturnValue(v3);
}
