// +[GCDAsyncSocket socketFromConnectedSocketFD:socketQueue:error:] @ 0x10020ef04 size=0x14
// local variable allocation has failed, the output may be wrong!
id __cdecl +[GCDAsyncSocket socketFromConnectedSocketFD:socketQueue:error:](id a1, SEL a2, int a3, id a4, id *a5)
{
  return objc_msgSend(
           a1,
           "socketFromConnectedSocketFD:delegate:delegateQueue:socketQueue:error:",
           *(_QWORD *)&a3,
           0,
           0,
           a4,
           a5);
}