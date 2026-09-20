// -[DLWOpenConnectSocket sendRawPacket:] @ 0x1001235e8
void __cdecl -[DLWOpenConnectSocket sendRawPacket:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x20

  v4 = objc_retain(a3);
  if ( -[DLWOpenConnectSocket sessionState](self, "sessionState") != 6 )
  {
    if ( !-[DLWOpenConnectSocket sessionState](self, "sessionState") )
      -[DLWOpenConnectSocket connect](self, "connect");
    if ( -[DLWOpenConnectSocket sessionState](self, "sessionState") == 5 )
    {
      if ( -[DLWOpenConnectSocket dtlsConnected](self, "dtlsConnected")
        && -[DLWOpenConnectSocket dtlsHandshaked](self, "dtlsHandshaked") )
      {
        -[DLWOpenConnectSocket sendDTLSFrameWithType:payload:](self, "sendDTLSFrameWithType:payload:", 0, v4);
      }
      else
      {
        -[DLWOpenConnectSocket sendCSTPFrameWithType:payload:](self, "sendCSTPFrameWithType:payload:", 0, v4);
      }
    }
    else
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
      -[NSMutableArray addObject:](v5, "addObject:", v4);
      objc_release(v5);
    }
  }
  objc_release(v4);
}
