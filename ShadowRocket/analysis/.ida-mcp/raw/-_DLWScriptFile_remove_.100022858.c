// -[DLWScriptFile remove] @ 0x100022858
bool __cdecl -[DLWScriptFile remove](DLWScriptFile *self, SEL a2)
{
  NSFileManager *v3; // x20
  NSString *v4; // x19
  unsigned __int8 v5; // w21

  v3 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptFile path](self, "path"));
  v5 = -[NSFileManager removeItemAtPath:error:](v3, "removeItemAtPath:error:", v4, 0);
  objc_release(v4);
  objc_release(v3);
  return v5;
}
