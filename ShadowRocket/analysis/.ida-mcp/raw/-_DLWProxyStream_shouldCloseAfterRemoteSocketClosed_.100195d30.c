// -[DLWProxyStream shouldCloseAfterRemoteSocketClosed] @ 0x100195d30
bool __cdecl -[DLWProxyStream shouldCloseAfterRemoteSocketClosed](DLWProxyStream *self, SEL a2)
{
  __int64 v3; // x20

  v3 = -[DLWProxyStream pendingLocalWrite](self, "pendingLocalWrite");
  if ( v3 >= 1 )
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 1);
  return v3 < 1;
}
