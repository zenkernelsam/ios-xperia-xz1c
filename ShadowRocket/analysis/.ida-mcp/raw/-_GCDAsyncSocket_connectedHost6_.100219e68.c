// -[GCDAsyncSocket connectedHost6] @ 0x100219e68
id __cdecl -[GCDAsyncSocket connectedHost6](GCDAsyncSocket *self, SEL a2)
{
  __int64 v2; // x29
  __int64 v3; // x30

  if ( self->socket6FD == -1 )
    return objc_autoreleaseReturnValue(0);
  else
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket connectedHostFromSocket6:](self, "connectedHostFromSocket6:", v2, v3)));
}
