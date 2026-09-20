// -[DLWProxyStream socketDidHandshake] @ 0x1001953bc
void __cdecl -[DLWProxyStream socketDidHandshake](DLWProxyStream *self, SEL a2)
{
  DLWBackend *v3; // x20
  DLWBackend *v4; // x20
  int v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    -[DLWBackend success](v4, "success");
    objc_release(v4);
  }
  if ( (-[DLWBaseStream flags](self, "flags") & 0x40800) == 0 || (-[DLWBaseStream flags](self, "flags") & 0x10000) != 0 )
  {
    v5 = 512;
  }
  else
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x200);
    v5 = 0x400000;
  }
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | v5);
  -[DLWProxyStream sendPendingData](self, "sendPendingData");
}
