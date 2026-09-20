// +[NSKeyedArchiver safe_archivedDataWithRootObject:] @ 0x1000e47e0
id __cdecl +[NSKeyedArchiver safe_archivedDataWithRootObject:](id a1, SEL a2, id a3)
{
  void *v3; // x19
  id v4; // x20
  DLWLogger *v5; // x21
  id v7; // [xsp+8h] [xbp-28h] BYREF

  if ( a3 )
  {
    v7 = 0;
    v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "archivedDataWithRootObject:requiringSecureCoding:error:", a3, 1, &v7));
    v4 = objc_retain(v7);
    if ( v4 && byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("NSKeyedArchiver archived data error => %@"), v4);
      objc_release(v5);
    }
    objc_release(v4);
  }
  else
  {
    v3 = 0;
  }
  return objc_autoreleaseReturnValue(v3);
}
