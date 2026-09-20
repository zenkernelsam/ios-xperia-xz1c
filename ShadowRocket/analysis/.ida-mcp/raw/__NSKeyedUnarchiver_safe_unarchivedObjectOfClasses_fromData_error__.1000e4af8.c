// +[NSKeyedUnarchiver safe_unarchivedObjectOfClasses:fromData:error:] @ 0x1000e4af8
id __cdecl +[NSKeyedUnarchiver safe_unarchivedObjectOfClasses:fromData:error:](id a1, SEL a2, id a3, id a4, id *a5)
{
  void *v6; // x19
  DLWLogger *v7; // x21

  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "unarchivedObjectOfClasses:fromData:error:", a3, a4));
  if ( a5 && *a5 && byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("NSKeyedUnarchiver unarchived object error => %@"), *a5);
    objc_release(v7);
  }
  return objc_autoreleaseReturnValue(v6);
}
