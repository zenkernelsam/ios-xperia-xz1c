// -[FMDatabaseQueue initWithURL:] @ 0x10023d8f8
FMDatabaseQueue *__cdecl -[FMDatabaseQueue initWithURL:](FMDatabaseQueue *self, SEL a2, id a3)
{
  void *v4; // x20
  FMDatabaseQueue *v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "path"));
  v5 = -[FMDatabaseQueue initWithPath:](self, "initWithPath:", v4);
  objc_release(v4);
  return v5;
}
