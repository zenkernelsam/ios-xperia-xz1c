// -[DLWMapLocalFile remove] @ 0x100095160
void __cdecl -[DLWMapLocalFile remove](DLWMapLocalFile *self, SEL a2)
{
  NSFileManager *v3; // x20
  NSString *v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMapLocalFile path](self, "path"));
  -[NSFileManager removeItemAtPath:error:](v3, "removeItemAtPath:error:", v4, 0);
  objc_release(v4);
  objc_release(v3);
}
