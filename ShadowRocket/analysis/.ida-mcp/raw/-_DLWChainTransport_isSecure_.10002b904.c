// -[DLWChainTransport isSecure] @ 0x10002b904
bool __cdecl -[DLWChainTransport isSecure](DLWChainTransport *self, SEL a2)
{
  unsigned __int8 v3; // w20
  NSDictionary *v4; // x19
  id v5; // x21

  if ( -[DLWChainTransport tlsStarted](self, "tlsStarted") )
    return 1;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport targetTLSSettings](self, "targetTLSSettings"));
  if ( -[NSDictionary count](v4, "count") )
  {
    v3 = 1;
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socket](self, "socket"));
    v3 = (unsigned __int8)objc_msgSend(v5, "isSecure");
    objc_release(v5);
  }
  objc_release(v4);
  return v3;
}
