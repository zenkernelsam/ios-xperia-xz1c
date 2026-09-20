// -[FMDatabase checkpoint:error:] @ 0x10023ad44
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[FMDatabase checkpoint:error:](FMDatabase *self, SEL a2, int a3, id *a4)
{
  return -[FMDatabase checkpoint:name:logFrameCount:checkpointCount:error:](
           self,
           "checkpoint:name:logFrameCount:checkpointCount:error:",
           *(_QWORD *)&a3,
           0,
           0,
           0,
           a4);
}
