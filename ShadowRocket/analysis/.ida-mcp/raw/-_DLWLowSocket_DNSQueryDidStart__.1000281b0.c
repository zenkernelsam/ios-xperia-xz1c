// -[DLWLowSocket DNSQueryDidStart:] @ 0x1000281b0 size=0x188
void __cdecl -[DLWLowSocket DNSQueryDidStart:](DLWLowSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSQueryScheduler *v5; // x21
  NSMutableDictionary *v6; // x21
  void *v7; // x22
  NSString *v8; // x21
  NSString *v9; // x22
  NSMutableDictionary *v10; // x23
  void *v11; // x22
  NSMutableDictionary *v12; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queryScheduler](self, "queryScheduler"));
  -[DLWDNSQueryScheduler addQuery:](v5, "addQuery:", v4);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queries](self, "queries"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "key"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v6, "setObject:forKeyedSubscript:", v4, v7);
  objc_release(v7);
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
  if ( (unsigned int)objc_msgSend(v4, "type") )
  {
    v9 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("%d:%@"),
             objc_msgSend(v4, "type"),
             v8));
    objc_release(v8);
    v8 = v9;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queries](self, "queries"));
  v11 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v10, "objectForKeyedSubscript:", v8));
  objc_release(v10);
  if ( v11 )
  {
    objc_msgSend(v11, "transferQuery:", v4);
  }
  else
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queries](self, "queries"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v12, "setObject:forKeyedSubscript:", v4, v8);
    objc_release(v12);
  }
  objc_release(v11);
  objc_release(v8);
  objc_release(v4);
}