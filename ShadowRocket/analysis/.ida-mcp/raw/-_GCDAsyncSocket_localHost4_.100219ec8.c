// -[GCDAsyncSocket localHost4] @ 0x100219ec8
id __cdecl -[GCDAsyncSocket localHost4](GCDAsyncSocket *self, SEL a2)
{
  __int64 v2; // x29
  __int64 v3; // x30

  if ( self->socket4FD == -1 )
    return objc_autoreleaseReturnValue(0);
  else
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket localHostFromSocket4:](self, "localHostFromSocket4:", v2, v3)));
}
