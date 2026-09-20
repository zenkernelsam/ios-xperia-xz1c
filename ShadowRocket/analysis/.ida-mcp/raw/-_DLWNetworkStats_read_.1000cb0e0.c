// -[DLWNetworkStats read] @ 0x1000cb0e0
void __cdecl -[DLWNetworkStats read](DLWNetworkStats *self, SEL a2)
{
  id v3; // x19
  void *v4; // x22
  void *v5; // x21
  NSFileManager *v6; // x22
  unsigned int v7; // w23
  id v8; // x22

  v3 = objc_retainAutoreleasedReturnValue((id)sub_100161974(self, a2));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "path"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByAppendingPathComponent:", CFSTR("NetworkUsage")));
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v7 = -[NSFileManager fileExistsAtPath:isDirectory:](v6, "fileExistsAtPath:isDirectory:", v5, 0);
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(
           +[NSKeyedUnarchiver safe_unarchiveObjectWithFile:](
             &OBJC_CLASS___NSKeyedUnarchiver,
             "safe_unarchiveObjectWithFile:",
             v5));
    if ( v8 )
      -[DLWNetworkStats setValuesForKeysWithDictionary:](self, "setValuesForKeysWithDictionary:", v8);
    objc_release(v8);
  }
  objc_release(v5);
  objc_release(v3);
}
