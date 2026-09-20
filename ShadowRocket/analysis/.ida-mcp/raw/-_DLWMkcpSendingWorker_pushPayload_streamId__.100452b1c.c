// -[DLWMkcpSendingWorker pushPayload:streamId:] @ 0x100452b1c
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWMkcpSendingWorker pushPayload:streamId:](DLWMkcpSendingWorker *self, SEL a2, id a3, unsigned int a4)
{
  __int64 v4; // x21
  id v6; // x19
  DLWMkcpSendingWindow *v7; // x22
  unsigned __int64 v8; // x23
  unsigned int v9; // w24
  bool v10; // w20
  DLWMkcpSendingWindow *v11; // x22

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  if ( -[DLWMkcpSendingWorker closed](self, "closed")
    || (v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window")),
        v8 = -[DLWMkcpSendingWindow length](v7, "length"),
        v9 = -[DLWMkcpSendingWorker windowSize](self, "windowSize"),
        objc_release(v7),
        v8 > v9) )
  {
    v10 = 0;
  }
  else
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window"));
    -[DLWMkcpSendingWindow push:payload:streamId:](
      v11,
      "push:payload:streamId:",
      -[DLWMkcpSendingWorker nextNumber](self, "nextNumber"),
      v6,
      v4);
    objc_release(v11);
    -[DLWMkcpSendingWorker setNextNumber:](
      self,
      "setNextNumber:",
      -[DLWMkcpSendingWorker nextNumber](self, "nextNumber") + 1);
    v10 = 1;
  }
  objc_release(v6);
  return v10;
}
