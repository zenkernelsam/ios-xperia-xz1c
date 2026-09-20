// -[FMResultSet objectAtIndexedSubscript:] @ 0x10023f2a8
// local variable allocation has failed, the output may be wrong!
// attributes: thunk
id __cdecl -[FMResultSet objectAtIndexedSubscript:](FMResultSet *self, SEL a2, int a3)
{
  return -[FMResultSet objectForColumnIndex:](self, "objectForColumnIndex:", *(_QWORD *)&a3);
}
