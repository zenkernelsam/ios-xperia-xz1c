// -[DLWDNSServer H3Address] @ 0x100078578
id __cdecl -[DLWDNSServer H3Address](DLWDNSServer *self, SEL a2)
{
  NSString *H3Address; // x0
  NSString *v4; // x20
  NSString *v5; // x0
  NSString *v6; // x8

  H3Address = self->_H3Address;
  if ( !H3Address )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](self, "address"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingFormat:](v4, "stringByAppendingFormat:", CFSTR("#h3")));
    v6 = self->_H3Address;
    self->_H3Address = v5;
    objc_release(v6);
    objc_release(v4);
    H3Address = self->_H3Address;
  }
  return objc_retainAutoreleaseReturnValue(H3Address);
}
