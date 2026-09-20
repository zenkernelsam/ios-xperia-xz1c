// -[DLWDNSPlainSocket writeData:] @ 0x1001c2268 size=0x1d4
void __cdecl -[DLWDNSPlainSocket writeData:](DLWDNSPlainSocket *self, SEL a2, id a3)
{
  DLWDNSServer *v4; // x19
  DLWRelaySocket *v5; // x21
  DLWRelaySocket *v6; // x21
  DLWRelaySocket *v7; // x21
  DLWDNSServer *v8; // x22
  NSString *v9; // x23
  DLWDNSServer *v10; // x24
  DLWRelaySocket *v11; // x21
  DLWDNSServer *v12; // x22
  NSString *v13; // x23
  DLWDNSServer *v14; // x20

  v4 = (DLWDNSServer *)objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket relay](self, "relay"));
  objc_release(v5);
  if ( v5 )
  {
    -[DLWDNSBaseSocket setTxPackets:](
      self,
      "setTxPackets:",
      (char *)-[DLWDNSPlainSocket txPackets](self, "txPackets") + 1);
    if ( -[DLWDNSPlainSocket waiting](self, "waiting") )
    {
      -[DLWDNSPlainSocket setWaiting:](self, "setWaiting:", 0);
      v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket relay](self, "relay"));
      -[DLWRelaySocket checkActiveWithTimeout:](v6, "checkActiveWithTimeout:", 60.0);
      objc_release(v6);
      v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket relay](self, "relay"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](v8, "host"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      -[DLWRelaySocket connectToHost:port:](v7, "connectToHost:port:", v9, -[DLWDNSServer port](v10, "port"));
      objc_release(v10);
      objc_release(v9);
      objc_release(v8);
      objc_release(v7);
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket relay](self, "relay"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](v12, "host"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    -[DLWRelaySocket writePayload:host:port:](
      v11,
      "writePayload:host:port:",
      v4,
      v13,
      -[DLWDNSServer port](v14, "port"));
    objc_release(v4);
    objc_release(v14);
    objc_release(v13);
    v4 = v12;
  }
  else
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket socket](self, "socket"));
    -[DLWRelaySocket writeData:](v11, "writeData:", v4);
  }
  objc_release(v4);
  objc_release(v11);
}