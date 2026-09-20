// -[DLWOpenConnectSocket isDisconnected] @ 0x10011f304
bool __cdecl -[DLWOpenConnectSocket isDisconnected](DLWOpenConnectSocket *self, SEL a2)
{
  unsigned __int8 v3; // w20
  DLWChainSocket *v4; // x19
  DLWChainSocket *v5; // x21

  if ( -[DLWOpenConnectSocket sessionState](self, "sessionState") == 6 )
    return 1;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
    v3 = -[DLWChainSocket isDisconnected](v5, "isDisconnected");
    objc_release(v5);
  }
  else
  {
    v3 = 1;
  }
  objc_release(v4);
  return v3;
}
