// -[DLWLowSocket DNSQueryForQueryKey:] @ 0x100028144 size=0x6c
id __cdecl -[DLWLowSocket DNSQueryForQueryKey:](DLWLowSocket *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableDictionary *v5; // x19
  void *v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queries](self, "queries"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}