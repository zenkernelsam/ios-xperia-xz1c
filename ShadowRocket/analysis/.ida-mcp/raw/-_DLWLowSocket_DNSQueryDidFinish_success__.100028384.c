// -[DLWLowSocket DNSQueryDidFinish:success:] @ 0x100028384 size=0x218
void __cdecl -[DLWLowSocket DNSQueryDidFinish:success:](DLWLowSocket *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w23
  id v6; // x19
  DLWDNSQueryScheduler *v7; // x20
  void *v8; // x20
  NSMutableDictionary *v9; // x22
  NSString *v10; // x22
  NSString *v11; // x24
  NSMutableDictionary *v12; // x25
  id v13; // x24
  NSMutableDictionary *v14; // x25
  void *v15; // x23
  unsigned int v16; // w25
  GCDLRUCache *v17; // x21
  void *v18; // x23
  void *v19; // x25

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queryScheduler](self, "queryScheduler"));
  -[DLWDNSQueryScheduler removeQuery:](v7, "removeQuery:", v6);
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "key"));
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queries](self, "queries"));
    -[NSMutableDictionary removeObjectForKey:](v9, "removeObjectForKey:", v8);
    objc_release(v9);
  }
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
  if ( (unsigned int)objc_msgSend(v6, "type") )
  {
    v11 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("%d:%@"),
              objc_msgSend(v6, "type"),
              v10));
    objc_release(v10);
    v10 = v11;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queries](self, "queries"));
  v13 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v12, "objectForKeyedSubscript:", v10));
  objc_release(v12);
  if ( v13 == v6 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queries](self, "queries"));
    -[NSMutableDictionary removeObjectForKey:](v14, "removeObjectForKey:", v10);
    objc_release(v14);
    if ( !v4 )
      goto LABEL_11;
  }
  else if ( !v4 )
  {
    goto LABEL_11;
  }
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "dnsResult"));
  v16 = (unsigned int)objc_msgSend(v15, "hasAny");
  objc_release(v15);
  if ( v16 )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket cache](self, "cache"));
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "dnsResult"));
    v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
    -[GCDLRUCache setObject:forKey:](v17, "setObject:forKey:", v18, v19);
    objc_release(v19);
    objc_release(v18);
    objc_release(v17);
  }
LABEL_11:
  objc_release(v13);
  objc_release(v10);
  objc_release(v8);
  objc_release(v6);
}