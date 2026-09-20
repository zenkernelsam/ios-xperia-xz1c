// -[NSMutableDictionary uniqueKeyForBaseKey:] @ 0x100126588
id __cdecl -[NSMutableDictionary uniqueKeyForBaseKey:](NSMutableDictionary *self, SEL a2, id a3)
{
  NSString *v5; // x22
  __int64 v6; // x24
  NSString *v7; // x23
  void *v8; // x23

  v5 = 0;
  v6 = 2;
  do
  {
    v7 = v5;
    v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@-%d"), a3, v6));
    objc_release(v7);
    v6 = (unsigned int)(v6 + 1);
    v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](self, "objectForKey:", v5));
    objc_release(v8);
  }
  while ( v8 );
  return objc_autoreleaseReturnValue(v5);
}
