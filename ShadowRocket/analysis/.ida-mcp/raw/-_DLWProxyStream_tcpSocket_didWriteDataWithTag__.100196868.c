// -[DLWProxyStream tcpSocket:didWriteDataWithTag:] @ 0x100196868
void __cdecl -[DLWProxyStream tcpSocket:didWriteDataWithTag:](DLWProxyStream *self, SEL a2, id a3, signed __int64 a4)
{
  char *v6; // x2

  if ( (-[DLWBaseStream flags](self, "flags", a3) & 1) != 0 )
  {
    -[DLWProxyStream close](self, "close");
  }
  else if ( a4 >= 1 )
  {
    if ( -[DLWProxyStream pendingRemoteWrite](self, "pendingRemoteWrite") >= a4 )
      v6 = (char *)-[DLWProxyStream pendingRemoteWrite](self, "pendingRemoteWrite") - a4;
    else
      v6 = 0;
    -[DLWProxyStream setPendingRemoteWrite:](self, "setPendingRemoteWrite:", v6);
    if ( (-[DLWBaseStream flags](self, "flags") & 0x2000000) != 0
      && !-[DLWProxyStream pendingRemoteWrite](self, "pendingRemoteWrite") )
    {
      -[DLWProxyStream resumeLocalRead](self, "resumeLocalRead");
    }
  }
}
