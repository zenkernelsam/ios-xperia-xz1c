// -[FMResultSet boolForColumnIndex:] @ 0x10023ebd4
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[FMResultSet boolForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  return -[FMResultSet intForColumnIndex:](self, "intForColumnIndex:", *(_QWORD *)&a3) != 0;
}
