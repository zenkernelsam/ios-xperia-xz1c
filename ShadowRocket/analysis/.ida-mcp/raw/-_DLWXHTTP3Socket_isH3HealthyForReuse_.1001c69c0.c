// -[DLWXHTTP3Socket isH3HealthyForReuse] @ 0x1001c69c0
bool __cdecl -[DLWXHTTP3Socket isH3HealthyForReuse](DLWXHTTP3Socket *self, SEL a2)
{
  double Current; // d8
  double v5; // d0
  double v6; // d8
  double v7; // d0

  if ( -[DLWXHTTPSocket closed](self, "closed") )
    return 0;
  if ( !-[DLWXHTTP3Socket h3Ready](self, "h3Ready") )
    return 1;
  if ( !self->conn || !self->h3conn )
    return 0;
  Current = CFAbsoluteTimeGetCurrent();
  -[DLWXHTTP3Socket lastIngressActive](self, "lastIngressActive");
  v6 = Current - v5;
  -[DLWXHTTP3Socket h3KeepAliveInterval](self, "h3KeepAliveInterval");
  return v6 < v7;
}
