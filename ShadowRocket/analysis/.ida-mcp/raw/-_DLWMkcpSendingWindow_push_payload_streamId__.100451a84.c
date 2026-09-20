// -[DLWMkcpSendingWindow push:payload:streamId:] @ 0x100451a84
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpSendingWindow push:payload:streamId:](
        DLWMkcpSendingWindow *self,
        SEL a2,
        unsigned int a3,
        id a4,
        unsigned int a5)
{
  __int64 v5; // x19
  __int64 v6; // x20
  id v8; // x23
  DLWMkcpDataSegment *v9; // x22
  NSMutableArray *v10; // x19

  v5 = *(_QWORD *)&a5;
  v6 = *(_QWORD *)&a3;
  v8 = objc_retain(a4);
  v9 = +[DLWMkcpDataSegment new](&OBJC_CLASS___DLWMkcpDataSegment, "new");
  -[DLWMkcpDataSegment setNumber:](v9, "setNumber:", v6);
  -[DLWMkcpDataSegment setPayload:](v9, "setPayload:", v8);
  objc_release(v8);
  -[DLWMkcpDataSegment setStreamId:](v9, "setStreamId:", v5);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow cache](self, "cache"));
  -[NSMutableArray addObject:](v10, "addObject:", v9);
  objc_release(v10);
  objc_release(v9);
}
