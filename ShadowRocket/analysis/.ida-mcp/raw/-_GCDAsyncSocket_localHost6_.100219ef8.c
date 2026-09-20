// -[GCDAsyncSocket localHost6] @ 0x100219ef8
id __cdecl -[GCDAsyncSocket localHost6](GCDAsyncSocket *self, SEL a2)
{
  __int64 v2; // x29
  __int64 v3; // x30

  if ( self->socket6FD == -1 )
    return objc_autoreleaseReturnValue(0);
  else
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket localHostFromSocket6:](self, "localHostFromSocket6:", v2, v3)));
}
