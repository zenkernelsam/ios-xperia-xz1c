// -[DLWWireguardSocket relaySocket:didReceiveData:] @ 0x10002ffc0
void __cdecl -[DLWWireguardSocket relaySocket:didReceiveData:](DLWWireguardSocket *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  DLWNetworkUsage *v6; // x21

  v5 = objc_retain(a4);
  v6 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v6, "proxyInBytes:", objc_msgSend(v5, "length"));
  objc_release(v6);
  if ( (self->flags & 2) != 0 )
    -[DLWWireguardSocket doReadData:](self, "doReadData:", v5);
  objc_release(v5);
}
