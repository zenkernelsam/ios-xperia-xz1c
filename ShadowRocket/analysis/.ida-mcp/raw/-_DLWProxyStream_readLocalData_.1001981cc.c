// -[DLWProxyStream readLocalData] @ 0x1001981cc
void __cdecl -[DLWProxyStream readLocalData](DLWProxyStream *self, SEL a2)
{
  if ( (-[DLWBaseStream flags](self, "flags") & 0x3000000) == 0 )
  {
    if ( -[DLWProxyStream pendingRemoteWrite](self, "pendingRemoteWrite") <= 0x10000 )
      -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -4, 2048);
    else
      -[DLWProxyStream suspendLocalRead](self, "suspendLocalRead");
  }
}
