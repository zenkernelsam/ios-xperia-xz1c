// -[DLWMDNSSocket removeQueryInfoForServiceRef:] @ 0x1001c14a0
void __cdecl -[DLWMDNSSocket removeQueryInfoForServiceRef:](DLWMDNSSocket *self, SEL a2, _DNSServiceRef_t *a3)
{
  NSValue *v4; // x19
  NSMutableDictionary *v5; // x22
  void *v6; // x21
  NSMutableDictionary *v7; // x20

  if ( a3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSValue valueWithPointer:](&OBJC_CLASS___NSValue, "valueWithPointer:"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMDNSSocket queryInfos](self, "queryInfos"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
    objc_release(v5);
    if ( objc_msgSend(v6, "serviceRef") )
    {
      DNSServiceRefDeallocate((DNSServiceRef)objc_msgSend(v6, "serviceRef"));
      objc_msgSend(v6, "setServiceRef:", 0);
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMDNSSocket queryInfos](self, "queryInfos"));
    -[NSMutableDictionary removeObjectForKey:](v7, "removeObjectForKey:", v4);
    objc_release(v7);
    objc_release(v6);
    objc_release(v4);
  }
}
