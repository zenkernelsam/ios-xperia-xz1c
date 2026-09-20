// +[DLWPathManager luaDirectory] @ 0x100179c64
id __cdecl +[DLWPathManager luaDirectory](id a1, SEL a2)
{
  id v2; // x19
  void *v3; // x21
  void *v4; // x20
  NSFileManager *v5; // x21
  unsigned int v6; // w22
  char v7; // w24
  NSFileManager *v8; // x21
  char v10; // [xsp+Fh] [xbp-31h] BYREF

  v2 = objc_retainAutoreleasedReturnValue((id)sub_100161974(a1, a2));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "path"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByAppendingPathComponent:", CFSTR("lua")));
  objc_release(v3);
  v10 = 0;
  v5 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v6 = -[NSFileManager fileExistsAtPath:isDirectory:](v5, "fileExistsAtPath:isDirectory:", v4, &v10);
  v7 = v10;
  objc_release(v5);
  if ( !v6 || (v7 & 1) == 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    -[NSFileManager createDirectoryAtPath:withIntermediateDirectories:attributes:error:](
      v8,
      "createDirectoryAtPath:withIntermediateDirectories:attributes:error:",
      v4,
      1,
      0,
      0);
    objc_release(v8);
  }
  objc_release(v2);
  return objc_autoreleaseReturnValue(v4);
}
