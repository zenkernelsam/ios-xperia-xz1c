// -[DLWTcpMatchScheduler leewayForDelay:] @ 0x1000b837c
unsigned __int64 __cdecl -[DLWTcpMatchScheduler leewayForDelay:](
        DLWTcpMatchScheduler *self,
        SEL a2,
        unsigned __int64 a3)
{
  unsigned __int64 v3; // x8

  v3 = 100000000;
  if ( a3 < 0x77359401 )
    v3 = 50000000;
  if ( a3 < 0x1DCD6501 )
    v3 = 10000000;
  if ( a3 >= 0x5F5E101 )
    return v3;
  else
    return 5000000;
}
