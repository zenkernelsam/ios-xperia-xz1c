// -[DLWVmessBackend drainStreamOutput:toData:] @ 0x1000cea98 size=0x8
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWVmessBackend drainStreamOutput:toData:](DLWVmessBackend *self, SEL a2, int a3, id *a4)
{
  return -[DLWVmessBackend drainStreamOutput:toData:toBuffer:](
           self,
           "drainStreamOutput:toData:toBuffer:",
           *(_QWORD *)&a3,
           a4,
           0);
}