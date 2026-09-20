// -[DLWDohSocket canFallbackTransportForQueryId:] @ 0x1001a5a0c size=0xd4
bool __cdecl -[DLWDohSocket canFallbackTransportForQueryId:](DLWDohSocket *self, SEL a2, unsigned __int16 a3)
{
  unsigned int v3; // w21
  DLWDNSServer *v5; // x19
  __int64 v6; // x22
  NSMutableIndexSet *v7; // x21
  NSMutableIndexSet *v8; // x23
  unsigned __int8 v9; // w20

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  if ( -[DLWDNSServer allowsH3Fallback](v5, "allowsH3Fallback") && (self->flags & 0x24) == 4 )
  {
    v6 = __rev16(v3);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](self, "querySet"));
    if ( (unsigned int)-[NSMutableIndexSet containsIndex:](v7, "containsIndex:", v6) )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](self, "h3QuerySet"));
      v9 = (unsigned __int8)-[NSMutableIndexSet containsIndex:](v8, "containsIndex:", v6);
      objc_release(v8);
    }
    else
    {
      v9 = 0;
    }
    objc_release(v7);
  }
  else
  {
    v9 = 0;
  }
  objc_release(v5);
  return v9;
}