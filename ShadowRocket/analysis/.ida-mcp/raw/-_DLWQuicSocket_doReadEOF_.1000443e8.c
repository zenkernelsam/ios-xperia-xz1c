// -[DLWQuicSocket doReadEOF] @ 0x1000443e8
void __cdecl -[DLWQuicSocket doReadEOF](DLWQuicSocket *self, SEL a2)
{
  __int64 lastError; // x0
  char *v4; // x0
  id v5; // x0
  NSString *v6; // x21
  id v7; // x20

  self->flags |= 0x4000u;
  if ( -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
  {
    -[DLWQuicSocket suspendReadSource](self, "suspendReadSource");
  }
  else
  {
    lastError = (unsigned int)self->lastError;
    if ( (_DWORD)lastError )
    {
      if ( (lastError & 0x80000000) != 0 )
        v4 = (char *)ngtcp2_strerror(lastError);
      else
        v4 = strerror(lastError);
      v6 = objc_retainAutoreleasedReturnValue(
             +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("quic socket write error => %s"),
               v4));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket otherError:](self, "otherError:", v6));
      objc_release(v6);
    }
    else
    {
      if ( self->sslError )
        v5 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket sslError:](self, "sslError:"));
      else
        v5 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket connectionClosedError](self, "connectionClosedError"));
      v7 = v5;
    }
    -[DLWQuicSocket closeWithError:](self, "closeWithError:", v7);
    objc_release(v7);
  }
}
