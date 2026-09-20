// -[DLWProxyStream backendClose] @ 0x100196d80
void __cdecl -[DLWProxyStream backendClose](DLWProxyStream *self, SEL a2)
{
  DLWChainSocket *v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  -[DLWChainSocket teardown](v3, "teardown");
  objc_release(v3);
  -[DLWBaseStream setRemote:](self, "setRemote:", 0);
  -[DLWBaseStream setBackend:](self, "setBackend:", 0);
}
