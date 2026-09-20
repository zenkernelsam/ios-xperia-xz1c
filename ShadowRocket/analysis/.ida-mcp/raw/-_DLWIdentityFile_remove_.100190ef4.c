// -[DLWIdentityFile remove] @ 0x100190ef4
void __cdecl -[DLWIdentityFile remove](DLWIdentityFile *self, SEL a2)
{
  id v2; // x19
  NSFileManager *v3; // x20
  unsigned int v4; // w21
  NSFileManager *v5; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWIdentityFile file](self, "file"));
  v3 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v4 = -[NSFileManager fileExistsAtPath:](v3, "fileExistsAtPath:", v2);
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    -[NSFileManager removeItemAtPath:error:](v5, "removeItemAtPath:error:", v2, 0);
    objc_release(v5);
  }
  objc_release(v2);
}
