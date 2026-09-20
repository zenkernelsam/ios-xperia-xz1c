// -[DLWServer luaFile] @ 0x1000638e4
id __cdecl -[DLWServer luaFile](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  NSString *v4; // x19
  NSBundle *v5; // x22
  NSString *v6; // x20
  __int64 v7; // x0
  __int64 v8; // x1
  NSString *v9; // x21
  id v10; // x22
  void *v11; // x23
  void *v12; // x24
  NSString *v13; // x23

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer path](self, "path"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSString stringByDeletingPathExtension](v3, "stringByDeletingPathExtension"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSBundle pathForResource:ofType:](v5, "pathForResource:ofType:", v4, CFSTR("lua")));
  objc_release(v5);
  if ( v6 )
  {
    v9 = objc_retain(v6);
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v7, v8));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "path"));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "stringByAppendingPathComponent:", CFSTR("lua")));
    objc_release(v11);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer path](self, "path"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "stringByAppendingPathComponent:", v13));
    objc_release(v13);
    objc_release(v12);
    objc_release(v10);
  }
  objc_release(v6);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v9);
}
