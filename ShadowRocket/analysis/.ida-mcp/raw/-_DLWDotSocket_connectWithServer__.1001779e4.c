// -[DLWDotSocket connectWithServer:] @ 0x1001779e4 size=0x78
void __cdecl -[DLWDotSocket connectWithServer:](DLWDotSocket *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  void *v6; // x22

  v4 = objc_retain(a3);
  -[DLWDNSBaseSocket setDnsServer:](self, "setDnsServer:", v4);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
  v6 = objc_msgSend(v4, "port");
  objc_release(v4);
  -[DLWDobSocket lookupHost:port:](self, "lookupHost:port:", v5, v6);
  objc_release(v5);
}