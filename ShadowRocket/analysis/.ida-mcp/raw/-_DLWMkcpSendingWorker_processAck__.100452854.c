// -[DLWMkcpSendingWorker processAck:] @ 0x100452854
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWMkcpSendingWorker processAck:](DLWMkcpSendingWorker *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x20
  DLWMkcpSendingWindow *v5; // x21
  unsigned int v6; // w20

  v3 = *(_QWORD *)&a3;
  if ( (int)(a3 - -[DLWMkcpSendingWorker firstUnacknowledged](self, "firstUnacknowledged")) < 0 )
    return 0;
  if ( (unsigned int)v3 - -[DLWMkcpSendingWorker nextNumber](self, "nextNumber") < 0x7FFFFFFF )
    return 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window"));
  v6 = -[DLWMkcpSendingWindow remove:](v5, "remove:", v3);
  objc_release(v5);
  if ( !v6 )
    return 0;
  -[DLWMkcpSendingWorker findFirstUnacknowledged](self, "findFirstUnacknowledged");
  return 1;
}
