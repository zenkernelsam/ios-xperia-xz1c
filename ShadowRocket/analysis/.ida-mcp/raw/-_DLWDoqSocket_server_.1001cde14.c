// -[DLWDoqSocket server] @ 0x1001cde14 size=0xe0
id __cdecl -[DLWDoqSocket server](DLWDoqSocket *self, SEL a2)
{
  DLWDNSServer *v3; // x20
  DLWDNSServer *v4; // x21
  unsigned int v5; // w22
  DLWDNSServer *v6; // x19
  NSString *v7; // x0
  NSString *v8; // x20

  if ( (self->flags & 0x40) != 0 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    if ( -[DLWDNSServer probeH3](v3, "probeH3") )
    {
      objc_release(v3);
    }
    else
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      v5 = -[DLWDNSServer isDoH3](v4, "isDoH3");
      objc_release(v4);
      objc_release(v3);
      if ( !v5 )
      {
        v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
        v7 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWDNSServer H3Address](v6, "H3Address"));
        goto LABEL_6;
      }
    }
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v6, "address"));
LABEL_6:
  v8 = v7;
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}