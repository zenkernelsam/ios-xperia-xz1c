// -[DLWProxyStream dequeueStream] @ 0x10019201c
void __cdecl -[DLWProxyStream dequeueStream](DLWProxyStream *self, SEL a2)
{
  GCDAsyncSocket *v3; // x20
  DLWProxyStreamDelegate *v4; // x20

  if ( (-[DLWBaseStream flags](self, "flags") & 0x200000) == 0 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    objc_release(v3);
    if ( v3 && (-[DLWBaseStream flags](self, "flags") & 0x80000) != 0 )
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFF7FFFF);
      -[DLWProxyStream sendCloseMessage](self, "sendCloseMessage");
    }
    else
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x200000);
      if ( (-[DLWBaseStream flags](self, "flags") & 0x100) == 0 )
      {
        v4 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream delegate](self, "delegate"));
        -[DLWProxyStreamDelegate proxyStreamDidDisconnect:withError:](
          v4,
          "proxyStreamDidDisconnect:withError:",
          self,
          0);
        objc_release(v4);
        -[DLWProxyStream setDelegate:](self, "setDelegate:", 0);
      }
    }
  }
}
