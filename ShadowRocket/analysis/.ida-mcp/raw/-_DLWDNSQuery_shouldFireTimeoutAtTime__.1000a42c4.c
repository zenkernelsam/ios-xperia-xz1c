// -[DLWDNSQuery shouldFireTimeoutAtTime:] @ 0x1000a42c4
bool __cdecl -[DLWDNSQuery shouldFireTimeoutAtTime:](DLWDNSQuery *self, SEL a2, double a3)
{
  _BOOL4 v5; // w0
  double v6; // d0

  v5 = -[DLWDNSQuery timeoutActive](self, "timeoutActive");
  if ( v5 )
  {
    -[DLWDNSQuery nextRetryTime](self, "nextRetryTime");
    LOBYTE(v5) = v6 <= a3;
  }
  return v5;
}
