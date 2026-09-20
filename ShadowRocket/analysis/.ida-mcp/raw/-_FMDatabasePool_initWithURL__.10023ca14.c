// -[FMDatabasePool initWithURL:] @ 0x10023ca14
FMDatabasePool *__cdecl -[FMDatabasePool initWithURL:](FMDatabasePool *self, SEL a2, id a3)
{
  void *v4; // x20
  FMDatabasePool *v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "path"));
  v5 = -[FMDatabasePool initWithPath:](self, "initWithPath:", v4);
  objc_release(v4);
  return v5;
}
