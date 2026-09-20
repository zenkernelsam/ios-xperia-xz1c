// -[DLWDNSPlainSocket setupSocket] @ 0x1001c17ec size=0x15c
void __cdecl -[DLWDNSPlainSocket setupSocket](DLWDNSPlainSocket *self, SEL a2)
{
  DLWUdpSocket *v3; // x20
  DLWDNSServer *v4; // x21
  id v5; // x22
  OS_dispatch_queue *v6; // x23
  DLWUdpSocket *v7; // x20
  DLWUdpSocket *v8; // x20
  DLWUdpSocket *v9; // x20
  DLWDNSServer *v10; // x21
  NSString *v11; // x22
  DLWDNSServer *v12; // x19

  v3 = objc_alloc(&OBJC_CLASS___DLWUdpSocket);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer uuid](v4, "uuid"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
  v7 = -[DLWUdpSocket initWithSocketId:delegate:queue:](v3, "initWithSocketId:delegate:queue:", v5, self, v6);
  -[DLWDNSPlainSocket setSocket:](self, "setSocket:", v7);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket socket](self, "socket"));
  -[DLWUdpSocket checkActiveWithTimeout:](v8, "checkActiveWithTimeout:", 60.0);
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket socket](self, "socket"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](v10, "host"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  -[DLWUdpSocket connectToHost:port:](v9, "connectToHost:port:", v11, -[DLWDNSServer port](v12, "port"));
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
}