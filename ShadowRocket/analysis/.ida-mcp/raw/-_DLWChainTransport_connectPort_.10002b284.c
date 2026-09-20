// -[DLWChainTransport connectPort] @ 0x10002b284
unsigned __int16 __cdecl -[DLWChainTransport connectPort](DLWChainTransport *self, SEL a2)
{
  DLWServer *v3; // x19
  DLWBackend *v4; // x0
  DLWBackend *v5; // x20
  unsigned __int16 v6; // w21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport server](self, "server"));
  if ( -[DLWServer supportsL3](v3, "supportsL3") )
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
  else
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport server](self, "server"));
  v5 = v4;
  v6 = -[DLWBackend finalPort](v4, "finalPort");
  objc_release(v5);
  objc_release(v3);
  return v6;
}
