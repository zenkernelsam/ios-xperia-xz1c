// -[FMDatabase checkpoint:name:error:] @ 0x10023ad58
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[FMDatabase checkpoint:name:error:](FMDatabase *self, SEL a2, int a3, id a4, id *a5)
{
  return -[FMDatabase checkpoint:name:logFrameCount:checkpointCount:error:](
           self,
           "checkpoint:name:logFrameCount:checkpointCount:error:",
           *(_QWORD *)&a3,
           a4,
           0,
           0,
           a5);
}
