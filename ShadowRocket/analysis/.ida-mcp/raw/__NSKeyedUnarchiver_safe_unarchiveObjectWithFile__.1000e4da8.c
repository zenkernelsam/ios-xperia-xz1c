// +[NSKeyedUnarchiver safe_unarchiveObjectWithFile:] @ 0x1000e4da8
id __cdecl +[NSKeyedUnarchiver safe_unarchiveObjectWithFile:](id a1, SEL a2, id a3)
{
  NSData *v4; // x19
  id v5; // x20
  void *v6; // x22
  void *v7; // x21
  id v8; // x23
  id v10; // [xsp+0h] [xbp-40h] BYREF
  id v11; // [xsp+8h] [xbp-38h] BYREF

  v11 = 0;
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSData dataWithContentsOfFile:options:error:](
           &OBJC_CLASS___NSData,
           "dataWithContentsOfFile:options:error:",
           a3,
           0,
           &v11));
  v5 = objc_retain(v11);
  if ( v4 && -[NSData length](v4, "length") )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "safe_systemObjectOfClasses"));
    v10 = v5;
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "safe_unarchivedObjectOfClasses:fromData:error:", v6, v4, &v10));
    v8 = objc_retain(v10);
    objc_release(v5);
    objc_release(v6);
    v5 = v8;
  }
  else
  {
    v7 = 0;
  }
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}
