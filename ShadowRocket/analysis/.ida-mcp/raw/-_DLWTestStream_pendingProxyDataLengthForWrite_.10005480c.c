// -[DLWTestStream pendingProxyDataLengthForWrite] @ 0x10005480c
unsigned __int64 __cdecl -[DLWTestStream pendingProxyDataLengthForWrite](DLWTestStream *self, SEL a2)
{
  NSData *v3; // x19
  NSUInteger v4; // x20

  if ( self->_peeked )
    return 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWTestStream pendingData](self, "pendingData"));
  v4 = -[NSData length](v3, "length");
  objc_release(v3);
  return v4;
}
