// -[FMDatabase initWithURL:] @ 0x10023828c
FMDatabase *__cdecl -[FMDatabase initWithURL:](FMDatabase *self, SEL a2, id a3)
{
  void *v4; // x20
  FMDatabase *v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "path"));
  v5 = -[FMDatabase initWithPath:](self, "initWithPath:", v4);
  objc_release(v4);
  return v5;
}
