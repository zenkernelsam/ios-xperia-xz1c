// -[FMDatabasePool initWithPath:flags:] @ 0x10023c9a4
// local variable allocation has failed, the output may be wrong!
FMDatabasePool *__cdecl -[FMDatabasePool initWithPath:flags:](FMDatabasePool *self, SEL a2, id a3, int a4)
{
  return -[FMDatabasePool initWithPath:flags:vfs:](self, "initWithPath:flags:vfs:", a3, *(_QWORD *)&a4, 0);
}
