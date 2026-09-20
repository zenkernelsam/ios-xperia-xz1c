// -[FMDatabaseQueue initWithPath:flags:] @ 0x10023d890
// local variable allocation has failed, the output may be wrong!
FMDatabaseQueue *__cdecl -[FMDatabaseQueue initWithPath:flags:](FMDatabaseQueue *self, SEL a2, id a3, int a4)
{
  return -[FMDatabaseQueue initWithPath:flags:vfs:](self, "initWithPath:flags:vfs:", a3, *(_QWORD *)&a4, 0);
}
