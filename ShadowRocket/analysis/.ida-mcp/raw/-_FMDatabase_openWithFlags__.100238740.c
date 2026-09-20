// -[FMDatabase openWithFlags:] @ 0x100238740
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[FMDatabase openWithFlags:](FMDatabase *self, SEL a2, int a3)
{
  return -[FMDatabase openWithFlags:vfs:](self, "openWithFlags:vfs:", *(_QWORD *)&a3, 0);
}
