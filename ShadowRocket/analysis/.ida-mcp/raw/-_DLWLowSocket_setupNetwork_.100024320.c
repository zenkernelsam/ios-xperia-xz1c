// -[DLWLowSocket setupNetwork] @ 0x100024320 size=0x11c
void __cdecl -[DLWLowSocket setupNetwork](DLWLowSocket *self, SEL a2)
{
  DLWServer *v3; // x21
  NSString *v4; // x22
  NSArray *v5; // x20
  DLWServer *v6; // x21
  NSString *v7; // x22
  NSArray *v8; // x23
  DLWServer *v9; // x21
  NSString *v10; // x22
  void *v11; // x24

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer ip](v3, "ip"));
  v5 = objc_retainAutoreleasedReturnValue(-[NSString componentsSeparatedByString:](v4, "componentsSeparatedByString:", CFSTR(",")));
  objc_release(v4);
  objc_release(v3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer dns](v6, "dns"));
  v8 = objc_retainAutoreleasedReturnValue(-[NSString componentsSeparatedByString:](v7, "componentsSeparatedByString:", CFSTR(",")));
  objc_release(v7);
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServer mtu](v9, "mtu"));
  v11 = (void *)-[NSString intValue](v10, "intValue");
  objc_release(v10);
  objc_release(v9);
  -[DLWLowSocket setupNetworkWithAddresses:nameservers:mtu:](
    self,
    "setupNetworkWithAddresses:nameservers:mtu:",
    v5,
    v8,
    v11);
  objc_release(v8);
  objc_release(v5);
}