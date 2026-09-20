// -[FMDatabaseQueue checkpoint:name:error:] @ 0x10023e07c
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[FMDatabaseQueue checkpoint:name:error:](FMDatabaseQueue *self, SEL a2, int a3, id a4, id *a5)
{
  return -[FMDatabaseQueue checkpoint:name:logFrameCount:checkpointCount:error:](
           self,
           "checkpoint:name:logFrameCount:checkpointCount:error:",
           *(_QWORD *)&a3,
           a4,
           0,
           0,
           a5);
}
