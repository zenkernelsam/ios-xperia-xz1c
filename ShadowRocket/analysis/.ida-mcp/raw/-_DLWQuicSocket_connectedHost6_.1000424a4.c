// -[DLWQuicSocket connectedHost6] @ 0x1000424a4
id __cdecl -[DLWQuicSocket connectedHost6](DLWQuicSocket *self, SEL a2)
{
  __int64 v2; // x29
  __int64 v3; // x30

  if ( self->socket6FD == -1 )
    return objc_autoreleaseReturnValue(0);
  else
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWQuicSocket connectedHostFromSocket6:](self, "connectedHostFromSocket6:", v2, v3)));
}
