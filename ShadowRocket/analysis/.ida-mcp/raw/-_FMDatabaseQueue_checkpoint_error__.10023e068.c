// -[FMDatabaseQueue checkpoint:error:] @ 0x10023e068
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[FMDatabaseQueue checkpoint:error:](FMDatabaseQueue *self, SEL a2, int a3, id *a4)
{
  return -[FMDatabaseQueue checkpoint:name:logFrameCount:checkpointCount:error:](
           self,
           "checkpoint:name:logFrameCount:checkpointCount:error:",
           *(_QWORD *)&a3,
           0,
           0,
           0,
           a4);
}
